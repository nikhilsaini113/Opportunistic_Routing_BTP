#include <bits/stdc++.h>
#include <time.h>
using namespace std;

int compute_no_of_packets_tramsmitted( /*unordered_set<int>destination_nodes, int start_node, vector<vector<int>>links,*/ map<pair<int,int>,double> cost){
    
    vector<double> probabilities;
    for (const auto& entry : cost) {
        probabilities.push_back(entry.second);
    }

    int n = probabilities.size();
    int totalOutcomes = 1 << n;  // 2^n outcomes
    vector<double> outcomes;

    for (int i = 0; i < totalOutcomes; ++i) {
        double outcomeProb = 1.0;

        for (int j = 0; j < n; ++j) {
            if (i & (1 << j)) {
                // If the j-th bit is 1, consider it as True
                outcomeProb *= probabilities[j];
            } else {
                // If the j-th bit is 0, consider it as False
                outcomeProb *= (1.0 - probabilities[j]);
            }
        }
        double temp=outcomeProb;
        if(outcomes.size()>0)
            temp+=outcomes.back();
        outcomes.push_back(temp);

    }
    int count =0;
    int noOfTransmissions=0;
    int packetsReceived=totalOutcomes-1;
    // for(auto it:outcomes){
    //     cout<<it<<" ";
    // }
    //cout<<endl;
    while(count<packetsReceived){
        double currentRandomNo=rand()%1000;
        //cout<<currentRandomNo<<endl;
        int nodesReceived=0;
        int i=0;
        while(i<totalOutcomes && currentRandomNo>outcomes[i]*1000){
            nodesReceived++;
            //cout<<currentRandomNo<<"-"<<outcomes[i]<<endl;
            i++;
        }
        //cout<<count<<" "<<nodesReceived<<" ";
        count=count|nodesReceived;
        //cout<<count<<endl;
        noOfTransmissions++;

    }
    return noOfTransmissions;

    // Display the outcomes
    // cout << fixed << setprecision(5);
    // cout << "Possible outcomes probabilities:" << endl;
    // for (double prob : outcomes) {
    //     cout << prob << endl;
    // }


}
int main(){
    map<pair<int, int>, double> cost = {
        {{0, 1}, 0.3},
        {{0, 2}, 0.3},
    };
    double avg_pck = 0;
    for(int i=0;i<10000;i++){
        int pkt = compute_no_of_packets_tramsmitted(cost);
        cout<<pkt<<",";
        avg_pck += pkt;
    }
    avg_pck /= 10000;
    cout << "Average transmissions " << avg_pck;

}