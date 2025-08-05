#include <bits/stdc++.h>
#include <time.h>
using namespace std;

#define IM1 2147483563
#define IM2 2147483399
#define AM (1.0/IM1)
#define IMM1 (IM1-1)
#define IA1 40014
#define IA2 40692
#define IQ1 53668
#define IQ2 52774
#define IR1 12211
#define IR2 3791
#define NTAB 32
#define NDIV (1+IMM1/NTAB)
#define EPS 1.2e-7
#define RNMX (1.0-EPS)

static long seed=time(NULL);

float randomgeneration(long idum)
{
    int j;
    long k;
    static long idum2=123456789;
    static long iy=0;
    static long iv[NTAB];
    float temp;
    if (idum <= 0)
    {
        //Initialize.
        if (-(idum) < 1)
            idum=1;                          //Be sure to preventidum=0.
        else idum = -(idum);
        idum2=(idum);
        for (j=NTAB+7; j>=0; j--)
        {
            //Load the table (after 8 warm-ups).
            k=(idum)/IQ1;
            idum=IA1*(idum-k*IQ1)-k*IR1;
            if (idum < 0)
                idum += IM1;
            if (j < NTAB)
                iv[j] = idum;
        }
        iy=iv[0];
    }
    k=(idum)/IQ1; //Start here when not initializing.
    idum=IA1*(idum-k*IQ1)-k*IR1; //Computeidum=(IA1*idum) % IM1without overflows by Schrage's method.
    if (idum < 0)
        idum += IM1;
    k=idum2/IQ2;
    idum2=IA2*(idum2-k*IQ2)-k*IR2; //Computeidum2=(IA2*idum) % IM2likewise.
    if (idum2 < 0) idum2 += IM2;
    j=iy/NDIV; //Will be in the range0..NTAB-1.
    iy=iv[j]-idum2; //Hereidumis , idumandidum2are combined to generate output.
    iv[j] = idum;
    if (iy < 1) iy += IMM1;
    if ((temp=AM*iy) > RNMX) return RNMX; //Because users don't expect endpoint values.
    else return temp;
}

map<pair<int,int>,double> get_next_hop(int start, set<pair<int,int>>&connections,map<pair<int,int>,double> cost){
    map<pair<int,int>,double>layer;
    for(auto it:cost){
        if(it.first.first==start){
            int node=it.first.second;
            if(connections.count({start,node})){
                layer.insert(it);
            }
        }
    }
    return layer;
}

vector<double>get_possible_outcomes(vector<double> probabilities){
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
    return outcomes;
}

int compute_no_of_packets_tramsmitted(int start, set<pair<int,int>>&connections, unordered_set<int>&dest, vector<int>&intermediate_layer, map<pair<int,int>,double> cost){
    //cout<<".";
    if(dest.count(start))return 0;

    map<pair<int, int>, double> layer=get_next_hop(start,connections,cost);

    vector<double> probabilities;
    for (const auto& entry : layer) {
        probabilities.push_back(1/entry.second);
    }

    int n = probabilities.size();
    int totalOutcomes = 1 << n;

    vector<double> outcomes=get_possible_outcomes(probabilities);

    int count =0;
    int noOfTransmissions=0;
    int packetsReceived=totalOutcomes-1;
    // for(auto it:outcomes){
    //     //cout<<it<<" ";
    // }
    ////cout<<endl;
    while(count<packetsReceived){
        double currentRandomNo=randomgeneration(seed);
        seed=seed+time(NULL);
        ////cout<<currentRandomNo<<endl;
        int nodesReceived=0;
        int i=0;
        while(i<totalOutcomes && currentRandomNo>outcomes[i]){
            nodesReceived++;
            ////cout<<currentRandomNo<<"-"<<outcomes[i]<<endl;
            i++;
        }
        ////cout<<count<<" "<<nodesReceived<<" ";
        bool found=false;
        for(auto it:intermediate_layer){
            if(it==start)found=true;
            //cout<<it<<" ";
        }
        if(!found){
            int index=0;
            for (int t : intermediate_layer) {
                if (((count & (1 << index)) == 0) && ((nodesReceived & (1 << index)) != 0)) {
                    int temp=1<<index;
                    //cout<<"sent:"<<start<<"->"<<intermediate_layer[index]<<endl;
                    noOfTransmissions += compute_no_of_packets_tramsmitted(t, connections, dest, intermediate_layer, cost);
                }
                else if(((count & (1 << index)) == 0) && ((nodesReceived & (1 << index)) == 0)){
                    int temp=1<<index;
                    //cout<<"failed:"<<start<<"->"<<intermediate_layer[index]<<endl;
                }
                index++;
            }
        }
        else{
            if(nodesReceived==1){
                //cout<<"sent:"<<start<<"->"<<endl;
            }
            else{
                //cout<<"failed:"<<start<<"->"<<endl;
                
            }
        }
        count=count|nodesReceived;
        ////cout<<count<<endl;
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
    int start=0;
    set<pair<int,int>>connections={{0,2},{2,4},{2,5}};//stores connection of optimal path
    unordered_set<int>dest={4,5};
    vector<int>intermediate_layer={2};
    map<pair<int, int>, double> cost = {
        {{0, 1}, 4},
        {{0, 2}, 2},
        {{0, 3}, 3},
        {{1, 4}, 7},
        {{2, 4}, 2},
        {{2, 5}, 5},
        {{3, 5}, 7}
    };

    int attempts=10000;

    double avg_pck = 0;
    for(int i=0;i<attempts;i++){
        int pkt= compute_no_of_packets_tramsmitted(start,connections,dest,intermediate_layer,cost);
        ////cout<<pkt<<",";
        avg_pck += pkt;
        //cout<<endl<<endl;
    }
    avg_pck /= attempts;
    cout << "Average transmissions " << avg_pck;
}

