#include <iostream>
#include <vector>
#include <fstream>
#include <cmath>
#include <algorithm>
#include <iomanip>

using namespace std;

struct Customer {
    int id;
    double x, y;
    int demand;
    int ready, due, service;
};

struct Stop {
    int custId;
    int deliveryAmount;
    double arrivalTime;
};

struct Route {
    vector<Stop> stops;
    int currentLoad;
    double totalDist;
};

vector<Customer> customers;
double distMatrix[100][100];
int CAP; 
int tabuList[100][100]; 

double calcDist(Customer a, Customer b) {
    return sqrt(pow(a.x - b.x, 2) + pow(a.y - b.y, 2));
}

bool checkFeasibility(Route &r) {
    if (r.currentLoad > CAP) return false;
    double currentTime = 0;
    int prevId = 0; 

    for (auto &s : r.stops) {
        double travelTime = distMatrix[prevId][s.custId];
        currentTime = max((double)customers[s.custId].ready, currentTime + travelTime);
        
        if (currentTime > customers[s.custId].due) return false;
        
        s.arrivalTime = currentTime;
        currentTime += customers[s.custId].service;
        prevId = s.custId;
    }
    if (max(0.0, currentTime + distMatrix[prevId][0]) > customers[0].due) return false;
    return true;
}

double getTotalCost(vector<Route> &solution) {
    double total = 0;
    for (auto &r : solution) {
        if (r.stops.empty()) continue;
        double d = 0;
        int prev = 0;
        for (auto &s : r.stops) {
            d += distMatrix[prev][s.custId];
            prev = s.custId;
        }
        d += distMatrix[prev][0]; 
        total += d;
    }
    return total;
}

int main() {
    ifstream infile("input.txt");
    if (!infile.is_open()) {
        cout << "Loi: Khong tim thay file input.txt!" << endl;
        return 1;
    }

    int n, numVehicles;
    infile >> n >> numVehicles >> CAP;
    customers.resize(n + 1);
    for (int i = 0; i <= n; i++) {
        infile >> customers[i].id >> customers[i].x >> customers[i].y 
               >> customers[i].demand >> customers[i].ready >> customers[i].due >> customers[i].service;
    }
    infile.close();

    for (int i = 0; i <= n; i++)
        for (int j = 0; j <= n; j++)
            distMatrix[i][j] = calcDist(customers[i], customers[j]);

    vector<Route> currentSol(numVehicles);
    vector<int> remainingDemand(n + 1);
    for (int i = 1; i <= n; i++) remainingDemand[i] = customers[i].demand;

    for (int i = 1; i <= n; i++) {
        for (int v = 0; v < numVehicles; v++) {
            if (remainingDemand[i] <= 0) break;
            int canTake = min(remainingDemand[i], CAP - currentSol[v].currentLoad);
            if (canTake > 0) {
                Stop s = {i, canTake, 0};
                currentSol[v].stops.push_back(s);
                currentSol[v].currentLoad += canTake;
                if (checkFeasibility(currentSol[v])) {
                    remainingDemand[i] -= canTake;
                } else {
                    currentSol[v].stops.pop_back();
                    currentSol[v].currentLoad -= canTake;
                }
            }
        }
    }

    vector<Route> bestSol = currentSol;
    double bestCost = getTotalCost(bestSol);

    cout << "Bat dau Tabu Search..." << endl;
    for (int iter = 0; iter < 100; iter++) {
        double localBestCost = 1e9;
        int bestC = -1, bestV = -1;

        for (int i = 1; i <= n; i++) {
            for (int v = 0; v < numVehicles; v++) {
                if (tabuList[i][v] > iter) continue; 

                int canTake = min(customers[i].demand, CAP - currentSol[v].currentLoad);
                if (canTake <= 0) continue;

                currentSol[v].stops.push_back({i, canTake, 0});
                currentSol[v].currentLoad += canTake;

                if (checkFeasibility(currentSol[v])) {
                    double currentCost = getTotalCost(currentSol);
                    if (currentCost < localBestCost) {
                        localBestCost = currentCost;
                        bestC = i; bestV = v;
                    }
                }
                currentSol[v].stops.pop_back();
                currentSol[v].currentLoad -= canTake;
            }
        }

        if (bestC != -1) {
            int canTake = min(customers[bestC].demand, CAP - currentSol[bestV].currentLoad);
            currentSol[bestV].stops.push_back({bestC, canTake, 0});
            currentSol[bestV].currentLoad += canTake;
            tabuList[bestC][bestV] = iter + 10; 

            if (localBestCost < bestCost) {
                bestCost = localBestCost;
                bestSol = currentSol;
            }
        }
    }

    cout << "---------------------------------------" << endl;
    cout << "KET QUA TOI UU (TABU SEARCH):" << endl;
    cout << "Tong quang duong: " << fixed << setprecision(2) << bestCost << endl;
    for (int v = 0; v < numVehicles; v++) {
        if (bestSol[v].stops.empty()) continue;
        cout << "Xe " << v + 1 << " (Load " << bestSol[v].currentLoad << "): Depot -> ";
        for (auto &s : bestSol[v].stops) cout << "Khach " << s.custId << "(" << s.deliveryAmount << ") -> ";
        cout << "Depot" << endl;
    }

    return 0;
}