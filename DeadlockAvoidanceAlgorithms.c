#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define MAX_PROCESSES 10
#define MAX_RESOURCES 10
#define INF 1e9

// ============================================================
//  DEADLOCK AVOIDANCE ALGORITHMS
//  Based on Chapter 8: Deadlocks (Pertemuan 7)
// ============================================================

int n;  // Number of processes
int m;  // Number of resource types

// Data Structures for Banker's Algorithm
int Available[MAX_RESOURCES];                    // Available[j] = k → k instances of Rj available
int Max[MAX_PROCESSES][MAX_RESOURCES];           // Max[i][j] = k → Pi may request at most k of Rj
int Allocation[MAX_PROCESSES][MAX_RESOURCES];    // Allocation[i][j] = k → Pi currently has k of Rj
int Need[MAX_PROCESSES][MAX_RESOURCES];          // Need[i][j] = Max[i][j] - Allocation[i][j]

// For Resource-Allocation Graph (single instance)
int resourceGraph[MAX_PROCESSES][MAX_RESOURCES]; // 0=none, 1=claim, 2=request, 3=assigned
int resourceInstances[MAX_RESOURCES];            // Instances per resource type (1 for single-instance)

// Process and Resource names for display
char procName[MAX_PROCESSES][10];
char resName[MAX_RESOURCES][10];

// ============================================================
//  UTILITY FUNCTIONS
// ============================================================

void initNames() {
    for (int i = 0; i < n; i++) sprintf(procName[i], "P%d", i);
    for (int j = 0; j < m; j++) sprintf(resName[j], "R%d", j);
}

void printMatrix(const char* label, int matrix[MAX_PROCESSES][MAX_RESOURCES]) {
    printf("\n  %s\n  ", label);
    printf("%-8s", "");
    for (int j = 0; j < m; j++) printf("%-8s", resName[j]);
    printf("\n  ");
    for (int j = 0; j < m; j++) printf("--------");
    printf("\n");
    for (int i = 0; i < n; i++) {
        printf("  %-6s  ", procName[i]);
        for (int j = 0; j < m; j++) printf("%-8d", matrix[i][j]);
        printf("\n");
    }
}

void printVector(const char* label, int vector[MAX_RESOURCES]) {
    printf("  %s: [", label);
    for (int j = 0; j < m; j++) {
        printf("%d", vector[j]);
        if (j < m - 1) printf(", ");
    }
    printf("]\n");
}

// Calculate Need matrix: Need[i][j] = Max[i][j] - Allocation[i][j]
void calculateNeed() {
    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++)
            Need[i][j] = Max[i][j] - Allocation[i][j];
}

// Check if vector1 <= vector2 (component-wise)
bool isLessOrEqual(int v1[MAX_RESOURCES], int v2[MAX_RESOURCES]) {
    for (int j = 0; j < m; j++)
        if (v1[j] > v2[j]) return false;
    return true;
}

// Copy vector
void copyVector(int dest[MAX_RESOURCES], int src[MAX_RESOURCES]) {
    for (int j = 0; j < m; j++) dest[j] = src[j];
}

// Add vector2 to vector1: result = v1 + v2
void addVectors(int result[MAX_RESOURCES], int v1[MAX_RESOURCES], int v2[MAX_RESOURCES]) {
    for (int j = 0; j < m; j++) result[j] = v1[j] + v2[j];
}

// ============================================================
//  SAFETY ALGORITHM (Banker's Algorithm)
//  Determines if system is in SAFE state
//  Returns: true if safe, false if unsafe
//  Output: safeSequence[] contains the order if safe
// ============================================================

bool safetyAlgorithm(int safeSequence[MAX_PROCESSES]) {
    int Work[MAX_RESOURCES];
    bool Finish[MAX_PROCESSES];
    int sequenceIdx = 0;
    
    // Step 1: Initialize
    copyVector(Work, Available);
    for (int i = 0; i < n; i++) Finish[i] = false;
    
    printf("\n  [Safety Algorithm] Initial State:\n");
    printVector("Work", Work);
    printf("  Finish: [");
    for (int i = 0; i < n; i++) printf("%s ", Finish[i] ? "T" : "F");
    printf("]\n");
    
    // Step 2-4: Find safe sequence
    bool progress;
    do {
        progress = false;
        for (int i = 0; i < n; i++) {
            if (!Finish[i] && isLessOrEqual(Need[i], Work)) {
                // Process Pi can finish
                printf("\n  → %s can execute (Need ≤ Work)\n", procName[i]);
                
                // Step 3: Pi finishes, release resources
                addVectors(Work, Work, Allocation[i]);
                Finish[i] = true;
                safeSequence[sequenceIdx++] = i;
                progress = true;
                
                printf("    Work = Work + Allocation[%s] = [", procName[i]);
                for (int j = 0; j < m; j++) printf("%d ", Work[j]);
                printf("]\n");
                printf("    Finish[%s] = true\n", procName[i]);
            }
        }
    } while (progress);
    
    // Step 4: Check if all processes finished
    bool allFinished = true;
    for (int i = 0; i < n; i++) {
        if (!Finish[i]) {
            allFinished = false;
            printf("\n  ✗ %s cannot finish → UNSAFE STATE\n", procName[i]);
        }
    }
    
    if (allFinished) {
        printf("\n  ✓ SAFE STATE! Safe Sequence: ");
        for (int i = 0; i < n; i++) {
            printf("%s", procName[safeSequence[i]]);
            if (i < n - 1) printf(" → ");
        }
        printf("\n");
    }
    
    return allFinished;
}

// ============================================================
//  RESOURCE-REQUEST ALGORITHM (Banker's Algorithm)
//  Handles resource request from process Pi
//  Returns: true if request granted, false if denied/wait
// ============================================================

bool resourceRequestAlgorithm(int pid, int Request[MAX_RESOURCES]) {
    printf("\n  [Resource Request] %s requests: [", procName[pid]);
    for (int j = 0; j < m; j++) printf("%d ", Request[j]);
    printf("]\n");
    
    // Step 1: Check Request ≤ Need
    if (!isLessOrEqual(Request, Need[pid])) {
        printf("  ✗ ERROR: Request exceeds maximum claim (Need)\n");
        return false;
    }
    printf("  ✓ Request ≤ Need: Valid\n");
    
    // Step 2: Check Request ≤ Available
    if (!isLessOrEqual(Request, Available)) {
        printf("  ⚠ Request > Available: %s must WAIT\n", procName[pid]);
        return false;
    }
    printf("  ✓ Request ≤ Available: Resources available\n");
    
    // Step 3: Pretend to allocate (save state for rollback)
    int savedAvailable[MAX_RESOURCES], savedAllocation[MAX_PROCESSES][MAX_RESOURCES];
    int savedNeed[MAX_PROCESSES][MAX_RESOURCES];
    
    copyVector(savedAvailable, Available);
    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++) {
            savedAllocation[i][j] = Allocation[i][j];
            savedNeed[i][j] = Need[i][j];
        }
    
    // Modify state
    for (int j = 0; j < m; j++) {
        Available[j] -= Request[j];
        Allocation[pid][j] += Request[j];
        Need[pid][j] -= Request[j];
    }
    
    printf("  [Pretend Allocation] New state:\n");
    printVector("Available", Available);
    
    // Step 4: Run Safety Algorithm
    int safeSeq[MAX_PROCESSES];
    bool isSafe = safetyAlgorithm(safeSeq);
    
    if (isSafe) {
        printf("\n  ✓ Request GRANTED - System remains in SAFE state\n");
        return true;
    } else {
        // Rollback
        printf("\n  ✗ Request DENIED - Would cause UNSAFE state\n");
        printf("  [Rollback] Restoring previous state...\n");
        copyVector(Available, savedAvailable);
        for (int i = 0; i < n; i++)
            for (int j = 0; j < m; j++) {
                Allocation[i][j] = savedAllocation[i][j];
                Need[i][j] = savedNeed[i][j];
            }
        return false;
    }
}

// ============================================================
//  RESOURCE-ALLOCATION GRAPH ALGORITHM
//  For SINGLE INSTANCE per resource type
//  Detects cycles to identify potential deadlock
// ============================================================

// DFS to detect cycle in wait-for graph
bool dfsCycle(int proc, bool visited[], bool recStack[], int waitFor[MAX_PROCESSES][MAX_PROCESSES]) {
    visited[proc] = true;
    recStack[proc] = true;
    
    for (int next = 0; next < n; next++) {
        if (waitFor[proc][next]) {  // proc waits for next
            if (!visited[next]) {
                if (dfsCycle(next, visited, recStack, waitFor))
                    return true;
            } else if (recStack[next]) {
                return true;  // Cycle detected
            }
        }
    }
    recStack[proc] = false;
    return false;
}

// Build wait-for graph from resource allocation (single instance)
bool detectCycleInGraph() {
    int waitFor[MAX_PROCESSES][MAX_PROCESSES] = {0};
    
    // Build wait-for: Pi → Pj if Pi waits for resource held by Pj
    for (int j = 0; j < m; j++) {
        int holder = -1, waiter = -1;
        for (int i = 0; i < n; i++) {
            if (resourceGraph[i][j] == 3) holder = i;      // Assigned to Pi
            else if (resourceGraph[i][j] == 2) waiter = i;  // Requested by Pi
        }
        if (holder != -1 && waiter != -1 && holder != waiter) {
            waitFor[waiter][holder] = 1;
            printf("  %s waits for %s (resource %s)\n", 
                   procName[waiter], procName[holder], resName[j]);
        }
    }
    
    // Detect cycle using DFS
    bool visited[MAX_PROCESSES] = {false};
    bool recStack[MAX_PROCESSES] = {false};
    
    for (int i = 0; i < n; i++) {
        if (!visited[i]) {
            if (dfsCycle(i, visited, recStack, waitFor)) {
                printf("\n  ✗ CYCLE DETECTED in wait-for graph → DEADLOCK POSSIBLE\n");
                return true;
            }
        }
    }
    printf("\n  ✓ No cycle in wait-for graph → No deadlock\n");
    return false;
}

// ============================================================
//  DISPLAY FUNCTIONS
// ============================================================

void displaySystemState() {
    printf("\n" "============================================================\n");
    printf("  CURRENT SYSTEM STATE\n");
    printf("============================================================\n");
    
    printVector("Available", Available);
    printMatrix("Max", Max);
    printMatrix("Allocation", Allocation);
    printMatrix("Need", Need);
}

void displayResourceGraph() {
    printf("\n  Resource-Allocation Graph (Single Instance):\n");
    printf("  Legend: 0=None, 1=Claim, 2=Request, 3=Assigned\n\n");
    printf("        ");
    for (int j = 0; j < m; j++) printf("%-4s", resName[j]);
    printf("\n  ");
    for (int j = 0; j < m; j++) printf("----");
    printf("\n");
    for (int i = 0; i < n; i++) {
        printf("  %-4s  ", procName[i]);
        for (int j = 0; j < m; j++) printf("%-4d", resourceGraph[i][j]);
        printf("\n");
    }
}

// ============================================================
//  INPUT FUNCTIONS
// ============================================================

void inputBankerData() {
    printf("\n  Enter number of processes: "); scanf("%d", &n);
    printf("  Enter number of resource types: "); scanf("%d", &m);
    
    initNames();
    
    printf("\n  Enter Available resources:\n");
    for (int j = 0; j < m; j++) {
        printf("    %s: ", resName[j]); scanf("%d", &Available[j]);
    }
    
    printf("\n  Enter Max matrix (max demand per process):\n");
    for (int i = 0; i < n; i++) {
        printf("    %s: ", procName[i]);
        for (int j = 0; j < m; j++) scanf("%d", &Max[i][j]);
    }
    
    printf("\n  Enter Allocation matrix (currently allocated):\n");
    for (int i = 0; i < n; i++) {
        printf("    %s: ", procName[i]);
        for (int j = 0; j < m; j++) scanf("%d", &Allocation[i][j]);
    }
    
    calculateNeed();
}

void inputResourceGraphData() {
    printf("\n  Enter number of processes: "); scanf("%d", &n);
    printf("  Enter number of resource types: "); scanf("%d", &m);
    
    initNames();
    
    printf("\n  Enter resource instances (1 for single-instance model):\n");
    for (int j = 0; j < m; j++) {
        printf("    %s: ", resName[j]); scanf("%d", &resourceInstances[j]);
    }
    
    printf("\n  Enter Resource-Allocation Graph:\n");
    printf("  Values: 0=None, 1=Claim, 2=Request, 3=Assigned\n");
    for (int i = 0; i < n; i++) {
        printf("    %s: ", procName[i]);
        for (int j = 0; j < m; j++) scanf("%d", &resourceGraph[i][j]);
    }
}

// ============================================================
//  MAIN MENU
// ============================================================

int main() {
    int choice, pid, Request[MAX_RESOURCES];
    int safeSequence[MAX_PROCESSES];
    
    printf("============================================================\n");
    printf("   DEADLOCK AVOIDANCE ALGORITHMS (Chapter 8)\n");
    printf("   Based on Pertemuan 7 Course Materials\n");
    printf("============================================================\n");
    
    while (true) {
        printf("\n" "  MAIN MENU:\n");
        printf("  [1] Banker's Algorithm - Safety Check\n");
        printf("  [2] Banker's Algorithm - Resource Request\n");
        printf("  [3] Resource-Allocation Graph (Single Instance)\n");
        printf("  [4] Display Current System State\n");
        printf("  [5] Input New Banker's Algorithm Data\n");
        printf("  [6] Input New Resource Graph Data\n");
        printf("  [0] Exit\n");
        printf("  Select: "); scanf("%d", &choice);
        
        switch (choice) {
            case 1:  // Safety Algorithm
                if (n == 0) {
                    printf("  ⚠ Please input data first (Option 5)\n");
                    break;
                }
                calculateNeed();
                displaySystemState();
                safetyAlgorithm(safeSequence);
                break;
                
            case 2:  // Resource Request
                if (n == 0) {
                    printf("  ⚠ Please input data first (Option 5)\n");
                    break;
                }
                printf("\n  Enter process ID (0-%d): ", n-1); scanf("%d", &pid);
                if (pid < 0 || pid >= n) {
                    printf("  ✗ Invalid process ID\n");
                    break;
                }
                printf("  Enter request vector:\n");
                for (int j = 0; j < m; j++) {
                    printf("    %s: ", resName[j]); scanf("%d", &Request[j]);
                }
                resourceRequestAlgorithm(pid, Request);
                break;
                
            case 3:  // Resource-Allocation Graph
                if (n == 0) {
                    printf("  ⚠ Please input graph data first (Option 6)\n");
                    break;
                }
                displayResourceGraph();
                detectCycleInGraph();
                break;
                
            case 4:  // Display State
                if (n == 0) {
                    printf("  ⚠ No data loaded\n");
                    break;
                }
                displaySystemState();
                break;
                
            case 5:  // Input Banker's Data
                inputBankerData();
                printf("\n  ✓ Data loaded successfully\n");
                break;
                
            case 6:  // Input Resource Graph Data
                inputResourceGraphData();
                printf("\n  ✓ Graph data loaded successfully\n");
                break;
                
            case 0:
                printf("\n  Exiting. Goodbye!\n");
                return 0;
                
            default:
                printf("  ✗ Invalid option\n");
        }
    }
    return 0;
}