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

struct similarity_data{
    vector<int>dest;
    int start;
    double IoU;
    double intersection;
    double _union;

    similarity_data(int s,vector<int>d,double iou){
        this->start=s;
        this->dest=d;
        this->IoU=iou;
        this->intersection=0;
        this->_union=0;
    }

    similarity_data(int s,vector<int>d,double iou, double i, double u){
        this->start=s;
        this->dest=d;
        this->IoU=iou;
        this->intersection=i;
        this->_union=u;
    }
};

vector<vector<int>> generate_combinations(vector<int>& nodes) {
    int n = nodes.size();
    vector<vector<int>> result;
    for (int mask = 1; mask < (1 << n); ++mask) {
        vector<int> combination;
        for (int i = 0; i < n; ++i) {
            if (mask & (1 << i)) {
                combination.push_back(nodes[i]);
            }
        }
        result.push_back(combination);
    }
    return result;
}


pair<double, double> compute_intersection_and_union_from_broadcast(
    int start,
    vector<int>& combo,
    double iou_val,
    vector<similarity_data>& broadcast
) {

    if (combo.size() == 1) {
        // Base case, probability of a single node is its intersection = union
        for (const auto& entry : broadcast) {
            if (start==entry.start && entry.dest == combo) {
                //cout<<start<<" "<<entry.intersection<<" "<<entry._union<<endl;
                return {entry.intersection, entry._union};
            }
        }
    }

    // Use inclusion-exclusion principle to compute union
    int n = combo.size();
    vector<vector<int>> subsets;

    // Generate all non-empty proper subsets
    for (int mask = 1; mask < (1 << n); ++mask) {
        vector<int> subset;
        for (int i = 0; i < n; ++i) {
            if (mask & (1 << i)) {
                subset.push_back(combo[i]);
            }
        }
        sort(subset.begin(),subset.end());
        subsets.push_back(subset);
    }

    double presum=0;
    for (const auto& subset : subsets) {
        // Find the matching entry in broadcast
        for (const auto& entry : broadcast) {
            if (start==entry.start && entry.dest == subset) {
                if (subset.size() % 2 == 1) {
                    presum += entry.intersection;
                } else {
                    presum -= entry.intersection;
                }
                break;
            }
        }
    }
    int t=1;
    if(n%2)t=-1;
    // Compute intersection using IoU
    double inter = (iou_val * presum) / (1 + t*iou_val);
    double uni = presum + (-1)*t*inter;
    return {inter,uni};
}


void precompute_IoU(
    int start,
    vector<similarity_data> &broadcast,
    map<pair<int,int>, double>& cost
){
    vector<int> nodes;
    for (auto& p : cost) {
        if(p.first.first==start)
            nodes.push_back(p.first.second);
    }
    // Remove duplicates
    sort(nodes.begin(), nodes.end());
    nodes.erase(unique(nodes.begin(), nodes.end()), nodes.end());

    // Generate all combinations
    vector<vector<int>> all_combinations = generate_combinations(nodes);

    for (auto& combo : all_combinations) {
        sort(combo.begin(),combo.end());
        
        if(combo.size()>1){
            for (auto& entry : broadcast) {
                if (start==entry.start && entry.dest == combo) {
                    //cout<<start<<" "<<entry.intersection<<" "<<entry._union<<endl;
                    pair<double,double>p=compute_intersection_and_union_from_broadcast(start,combo,entry.IoU,broadcast);
                    entry.intersection=p.first;
                    entry._union=p.second;
                }
            }
        }   
        else{
                      
            for (auto& entry : broadcast) {
                if (start==entry.start && entry.dest == combo) {
                    entry.intersection=entry.IoU;
                    entry._union=entry.IoU;
                }
            }
        }
    }
}

bool are_vectors_equal(const vector<int>& a, const vector<int>& b) {
    return a.size() == b.size() && equal(a.begin(), a.end(), b.begin());
}

vector<vector<int>> generate_supersets(const vector<int>& subset, const vector<int>& all_nodes) {
    vector<int> diff;
    for (int node : all_nodes) {
        if (find(subset.begin(), subset.end(), node) == subset.end()) {
            diff.push_back(node);
        }
    }

    vector<vector<int>> supersets;
    int n = diff.size();
    for (int mask = 0; mask < (1 << n); ++mask) {
        vector<int> superset = subset;
        for (int i = 0; i < n; ++i) {
            if (mask & (1 << i)) {
                superset.push_back(diff[i]);
            }
        }
        sort(superset.begin(), superset.end());
        supersets.push_back(superset);
    }
    return supersets;
}

double get_intersection_from_broadcast(int start, const vector<int>& subset, const vector<similarity_data>& broadcast) {
    for (const auto& entry : broadcast) {
        if (start==entry.start && are_vectors_equal(entry.dest, subset)) {
            return entry.intersection;
        }
    }
    return 0.0; // not found
}


double probability_exactly_this_subset(
    int start,
    const vector<int>& subset,
    const vector<int>& all_nodes,
    const vector<similarity_data>& broadcast
) {
    double result = 0.0;
    vector<vector<int>> supersets = generate_supersets(subset, all_nodes);
    
    for (auto& superset : supersets) {
        double sign = ((superset.size() - subset.size()) % 2 == 0) ? 1.0 : -1.0;
        result += sign * get_intersection_from_broadcast(start, superset, broadcast);
    }
    return result;
}

vector<double> list_all_probabilities(
    int start,
    vector<similarity_data>& broadcast,
    vector<int>& all_nodes
) {
    vector<vector<int>> all_subsets = generate_combinations(all_nodes);
    vector<double>probability_cdf;
    double sum = 0;
    probability_cdf.push_back(0.0);
    //cout << "\n=== Probabilities of exactly these nodes receiving ===\n";
    for (const auto& subset : all_subsets) {
        double prob = probability_exactly_this_subset(start, subset, all_nodes, broadcast);
        sum +=prob;
        //cout << "P([ ";
        //for (int n : subset) cout << n << " ";
        double temp=probability_cdf.back()+prob;
        probability_cdf.push_back(temp);
        //cout << "] only) = " << prob << "\n";
    }
    for(auto &it: probability_cdf){
        it+=1.0-sum;
    }
    //cout << "P([ ] none) = " << 1.0 - sum << "\n";

    return probability_cdf;
}


vector<double> get_cdf(
    int start,
    map<pair<int, int>,double> cost,
    vector<similarity_data> &broadcast
){
    vector<int> nodes;
    for (auto& p : cost) {
        if(p.first.first==start)
            nodes.push_back(p.first.second);
    }
    sort(nodes.begin(), nodes.end());

    // Now compute all exclusive probabilities
    vector<double> cdf=list_all_probabilities(start, broadcast, nodes);
    return cdf;
}




int compute_no_of_packets_tramsmitted(
    /*unordered_set<int>destination_nodes, int start_node, vector<vector<int>>links,*/ 
    map<pair<int,int>,double> cost,
    vector<similarity_data> broadcast
){
    
    vector<double> probabilities;
    for (const auto& entry : cost) {
        probabilities.push_back(entry.second);
    }

    int n = probabilities.size();
    int totalOutcomes = 1 << n;  // 2^n outcomes
    vector<double> outcomes=get_cdf(0,cost,broadcast);
    for(auto it:outcomes){
        cout<<it<<" ";
    }
    cout<<endl;

    // for (int i = 0; i < totalOutcomes; ++i) {
    //     double outcomeProb = 1.0;

    //     for (int j = 0; j < n; ++j) {
    //         if (i & (1 << j)) {
    //             // If the j-th bit is 1, consider it as True
    //             outcomeProb *= probabilities[j];
    //         } else {
    //             // If the j-th bit is 0, consider it as False
    //             outcomeProb *= (1.0 - probabilities[j]);
    //         }
    //     }
    //     double temp=outcomeProb;
    //     if(outcomes.size()>0)
    //         temp+=outcomes.back();
    //     outcomes.push_back(temp);

    // }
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

    set<pair<int,int>>connections={
        {0,1},
        {0,2}
    };

    map<pair<int, int>, double> cost = {
        {{0, 1}, 4},
        {{0, 2}, 2},
    };

    vector<similarity_data> broadcast={
        {0,{1},1/cost[{0,1}]},
        {0,{2},1/cost[{0,2}]},
        {0,{1,2},0.25}
    };

    precompute_IoU(0,broadcast,cost);

    double avg_pck = 0;
    int attempts=10000;
    for(int i=0;i<attempts;i++){
        int pkt = compute_no_of_packets_tramsmitted(cost,broadcast);
        //cout<<pkt<<",";
        avg_pck += pkt;
    }
    avg_pck /= attempts;
    cout << "Average transmissions " << avg_pck;

}