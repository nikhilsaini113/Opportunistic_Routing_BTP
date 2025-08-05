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

//#############################
//OUTCOME COMPUTATION ENDS HERE
//#############################




map<int, vector<int>> build_destination_to_intermediates(
    //maps destination to nodes via which it can be reached
    set<pair<int,int>>& connections,
    unordered_set<int>& dest)
{
    map<int, vector<int>> destination_to_intermediates;

    for (const auto& conn : connections) {
        int from = conn.first;
        int to = conn.second;

        if (dest.count(to)) {
            // If this connection leads to a destination, record the intermediate node
            destination_to_intermediates[to].push_back(from);
        }
    }

    return destination_to_intermediates;
}


bool can_reach_all_destinations(
    //checks if the provided intermediate nodes are sufficient to reach destination nodes
    const map<int, vector<int>>& destination_to_intermediates,
    const vector<int>& intermediate_nodes_reached)
{
    unordered_set<int> reached_set(intermediate_nodes_reached.begin(), intermediate_nodes_reached.end());

    for (const auto& pair : destination_to_intermediates) {

        int dest = pair.first;
        const auto& intermediates = pair.second;
        bool reachable = false;
        for (int intermediate : intermediates) {
            if (reached_set.count(intermediate)) {
                reachable = true;
                break;
            }
        }
        if (!reachable) return false; // This destination is unreachable
    }

    return true; // All destinations are reachable
}


vector<int> get_reached_intermediate_nodes(
    //derives reached intermediate nodes from the bitmask
    int bitmask,
    const vector<int>& intermediate_nodes)
{
    vector<int> reached_nodes;
    int n = intermediate_nodes.size();
    for (int i = 0; i < n; ++i) {
        if (bitmask & (1 << i)) {
            reached_nodes.push_back(intermediate_nodes[n - i - 1]);
        }
    }

    return reached_nodes;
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


vector <int> simulate_intermediate_layer(
    int start,
    map<pair<int, int>, double> &cost,
    vector<int>&intermediate_layer,
    map<int, vector<int>> &destination_to_intermediates,
    int &transmissions,
    vector<similarity_data> broadcast
){
    vector<double>probabilities;
    for (const auto& entry : cost) {
        if (entry.first.first == 0) {
            probabilities.push_back(1.0 / entry.second);
        }
    }

    //vector<double>outcomes=get_possible_outcomes(probabilities);
    vector<double>outcomes=get_cdf(start,cost,broadcast);

    int totalOutcomes = 1 << probabilities.size();
    int count=0;
    while (true) {
        double currentRandomNo = randomgeneration(seed);
        seed += time(NULL);
        //cout<<currentRandomNo<<" ";
        int nodesReceived = 0;
        int i = 0;

        while (i < totalOutcomes && currentRandomNo >= outcomes[i]) {
            nodesReceived++;
            i++;
        }

        count = count | nodesReceived;

        vector<int> reached = get_reached_intermediate_nodes(count, intermediate_layer);
        transmissions++;

        if (can_reach_all_destinations(destination_to_intermediates, reached)) {
            return reached;
        }

    }
    return {};
}


struct Node_for_forwarderSet{
    vector<int>obtained_forwarder_set;
    vector<pair<int,int>>actual;

    Node_for_forwarderSet() {}

    Node_for_forwarderSet(const vector<int>& fs, const vector<pair<int, int>>& a){

    
        obtained_forwarder_set=fs;
        actual=a;
    }

};

map<int, vector<int>> get_optimal_intermediate_to_destinations(
    vector<int>& obtained_forwarder_set,
    vector<Node_for_forwarderSet>& forwarder_sets
) {
    map<int, vector<int>> result;

    // Make a sorted copy of the input vector
    vector<int> sorted_input = obtained_forwarder_set;
    sort(sorted_input.begin(), sorted_input.end());

    for (const auto& node : forwarder_sets) {
        vector<int> sorted_candidate = node.obtained_forwarder_set;
        sort(sorted_candidate.begin(), sorted_candidate.end());

        if (sorted_candidate == sorted_input) {
            for (const auto& p : node.actual) {
                int destination = p.first;
                int intermediate = p.second;
                result[intermediate].push_back(destination);
            }
            break;
        }
    }

    return result;
}


int simulate_destination_layer(
    int start,
    pair<int, vector<int>> final_layer,
    map<pair<int, int>, double>& cost,
    vector<similarity_data> broadcast
){

    vector<double> probabilities;

    // for (const auto& entry : cost) {
    //     if (entry.first.first == final_layer.first &&
    //         find(final_layer.second.begin(), final_layer.second.end(), entry.first.second) != final_layer.second.end())
    //     {
    //         probabilities.push_back(1.0 / entry.second);
    //     }
    // }

    vector<double> outcomes = get_cdf(start,cost,broadcast);

    int totalOutcomes = 1 << probabilities.size();
    int count = 0;
    int transmissions = 0;

    while (count != totalOutcomes - 1) {
        double currentRandomNo = randomgeneration(seed);
        seed += time(NULL);

        int nodesReceived = 0;
        int i = 0;

        while (i < totalOutcomes && currentRandomNo >= outcomes[i]) {
            nodesReceived++;
            i++;
        }

        count = count | nodesReceived;
        transmissions++;
    }

    return transmissions;
}


int simulate_all_destination_layers(
    map<int, vector<int>>& result,
    map<pair<int, int>, double>& cost,
    vector<similarity_data> broadcast
){
    int total_transmissions = 0;

    for (const auto& entry : result) {
        pair<int, vector<int>> final_layer = {entry.first, entry.second};
        int transmissions = simulate_destination_layer(entry.first,final_layer, cost,broadcast);
        total_transmissions += transmissions;
    }

    return total_transmissions;
}


int simulate_all_layers(
    map<pair<int, int>, double> cost,
    vector<int>intermediate_layer,
    map<int, vector<int>> destination_to_intermediates,
    vector<Node_for_forwarderSet>& forwarder_sets,
    vector<similarity_data> broadcast
){
    int transmissions=0;
    vector<int>obtained_forwarder_set=simulate_intermediate_layer(0,cost,intermediate_layer,destination_to_intermediates,transmissions,broadcast);
    // for(auto it:derived_intermediates){
    //     cout<<it<<" ";
    // }
    // cout<<"PPPPPPPPPPPPPPPPP\n";
    map<int, vector<int>> result=get_optimal_intermediate_to_destinations(obtained_forwarder_set,forwarder_sets);
    // for(auto final_layer:result){
    //     cout<<final_layer.first<<" ";
    //     for(auto it:final_layer.second){
    //         cout<<it<<" ";
    //     }
    //     cout<<endl;
    // }
    // cout<<"--------\n";
    transmissions+=simulate_all_destination_layers(result,cost,broadcast);
    return transmissions;
}

struct NetworkData {
    set<pair<int, int>> connections;
    unordered_set<int> dest;
    vector<int> intermediate_layer;
    map<pair<int, int>, double> cost;
    vector<Node_for_forwarderSet> forwarder_sets;
    vector<similarity_data> broadcast;
};

NetworkData remap_network_data(
    set<pair<int, int>>& connections,
    unordered_set<int>& dest,
    vector<int>& intermediate_layer,
    map<pair<int, int>, double>& cost,
    vector<Node_for_forwarderSet>& forwarder_sets,
    vector<int>& nodes_present,
    vector<similarity_data>& broadcast
) {
    // Step 1: Generate old-to-new mapping
    map<int, int> node_remap;
    for (int i = 0; i < nodes_present.size(); ++i) {
        node_remap[nodes_present[i]] = i;
    }

    unordered_set<int> nodes_present_set(nodes_present.begin(), nodes_present.end());
    NetworkData updated;

    // Step 2: Remap connections
    for (auto it : connections) {
        int u=it.first;
        int v=it.second;
        if (nodes_present_set.count(u) && nodes_present_set.count(v)) {
            updated.connections.insert({node_remap[u], node_remap[v]});
        }
    }

    // Step 3: Remap dest
    for (int d : dest) {
        if (nodes_present_set.count(d)) {
            updated.dest.insert(node_remap[d]);
        }
    }

    // Step 4: Remap intermediate_layer
    for (int i : intermediate_layer) {
        if (nodes_present_set.count(i)) {
            updated.intermediate_layer.push_back(node_remap[i]);
        }
    }

    // Step 5: Remap cost
    for (const auto& it : cost) {
        pair<int,int> edge=it.first;
        int c=it.second;
        if (nodes_present_set.count(edge.first) && nodes_present_set.count(edge.second)) {
            updated.cost[{node_remap[edge.first], node_remap[edge.second]}] = c;
        }
    }

    // Step 6: Remap forwarder_sets
    for (const auto& node : forwarder_sets) {
        bool valid = true;
        Node_for_forwarderSet remapped_node;
        
        for (int inter : node.obtained_forwarder_set) {
            if (nodes_present_set.count(inter)) {
                remapped_node.obtained_forwarder_set.push_back(node_remap[inter]);
            } else {
                valid = false;
                break;
            }
        }

        if (!valid) continue;

        for (const auto& p : node.actual) {
            int dest = p.first;
            int from = p.second;
            if (nodes_present_set.count(dest) && nodes_present_set.count(from)) {
                remapped_node.actual.push_back({node_remap[dest], node_remap[from]});
            } else {
                valid = false;
                break;
            }
        }

        if (valid) {
            updated.forwarder_sets.push_back(remapped_node);
        }
    }

    // Step 7: Remap broadcast
    for (const auto& b : broadcast) {
        if (!nodes_present_set.count(b.start)) continue;

        vector<int> remapped_dest;
        bool valid = true;

        for (int d : b.dest) {
            if (nodes_present_set.count(d)) {
                remapped_dest.push_back(node_remap[d]);
            } else {
                valid = false;
                break;
            }
        }

        if (!valid) continue;

        //double sum_probs = 0;
        // for (int d : remapped_dest) {
        //     auto original_node = nodes_present[d]; // reverse remap
        //     double prob = 1.0 / cost[{b.start, original_node}];  // get original cost
        //     sum_probs += prob;
        // }

        //similarity_data remapped_b(node_remap[b.start], remapped_dest, b.IoU);

        updated.broadcast.push_back(similarity_data(node_remap[b.start], remapped_dest, b.IoU));
    }

    return updated;
}

void print_network_data(const NetworkData& data) {
    cout << "\nUpdated Connections:\n";
    for (auto it : data.connections){
        int u=it.first;
        int v=it.second;
        cout << u << " -> " << v << endl;
    }
    cout << "\nUpdated Destinations:\n";
    for (int d : data.dest)
        cout << d << " ";
    cout << endl;

    cout << "\nUpdated Intermediate Layer:\n";
    for (int i : data.intermediate_layer)
        cout << i << " ";
    cout << endl;

    cout << "\nUpdated Cost Map:\n";
    for (auto it : data.cost){
        pair<int,int> edge=it.first;
        double c=it.second;
        cout << edge.first << " -> " << edge.second << " : " << c << endl;
    }
    cout << "\nForwarder Sets:\n";
    for (const auto& node : data.forwarder_sets) {
        cout << "  Obtained Forwarder Set: ";
        for (int i : node.obtained_forwarder_set) {
            cout << i << " ";
        }
        cout << "\n  Actual Pairs (Dest <- From): ";
        for (auto p : node.actual) {
            cout << "(" << p.first << " <- " << p.second << ") ";
        }
        cout << "\n";
    }

    cout<<"\nBroadcast data\n";
    for (auto& it : data.broadcast) {
        vector<int>combo=it.dest;
        cout << it.start<< "[ ";
        for (int n : combo) cout << n << " ";
        cout << "] = " << "IoU: " <<it.IoU << " intersection: "<< it.intersection << " union: " << it._union << endl;
    }
}

int main() {
    int start=0;
    set<pair<int,int>>connections={
        {0,1},
        {0,2},
        {0,3},
        {1,4},
        {2,4},
        {2,5},
        {3,5}
    };//stores connection of optimal path
    unordered_set<int>dest={4,5};
    vector<int>intermediate_layer={1,2,3};
    map<pair<int, int>, double> cost = {
        {{0, 1},6},//4 6 7 8 13 09 2 2 11 (6) 5 10 51
        {{0, 2},2},//3 4 5 6 19 11 4 4 13 2 3 08 34
        {{0, 3},4},//5 7 9 9 15 10 3 5 07 4 7 12 43
        {{1, 4},2},//2 7 6 5 18 11 2 2 17 2 5 06 49
        {{2, 4},8},//8 8 4 7 14 09 3 2 07 8 7 10 37
        {{2, 5},6},//6 3 8 4 15 11 3 4 13 6 3 12 45
        {{3, 5},4} //7 5 6 8 16 10 4 4 11 4 5 08 38
    };
    
    // Only these nodes are present
    vector<int> nodes_present = {0, 2, 4, 5}; // node 2 is missing

    vector<Node_for_forwarderSet> forwarder_sets={
        {{1,2},{{4,2},{5,2}}},
        {{2},{{4,2},{5,2}}},
        {{2,3},{{4,2},{5,2}}},
        {{1,3},{{4,1},{5,3}}},
        {{1,2,3},{{4,1},{5,3}}},
    };

    vector<similarity_data> broadcast={
        {0,{1},1/cost[{0,1}]},
        {0,{2},1/cost[{0,2}]},
        {0,{1,2},0.375},
        {0,{3},1/cost[{0,3}]},
        {0,{1,3},0.375},
        {0,{2,3},0.25},
        {0,{1,2,3},0.1111111111},
        {1,{4},1/cost[{1,4}]},
        {2,{4},1/cost[{2,4}]},
        {2,{5},1/cost[{2,5}]},
        {2,{4,5},0.05},
        {3,{5},1/cost[{3,5}]},
    };
    // Call remapping
    NetworkData updated = remap_network_data(connections, dest, intermediate_layer, cost, forwarder_sets, nodes_present,broadcast);

    //
    map<int,bool>iou_check;
    for(auto it: updated.cost){
        if(iou_check[it.first.first]==false){
            iou_check[it.first.first]=true;
            //get_IoU_from_user(it.first.first,broadcast,connections);
            precompute_IoU(it.first.first,updated.broadcast,updated.cost);
        }
    }

    // Print result
    print_network_data(updated);


    
    map<int, vector<int>> destination_to_intermediates=build_destination_to_intermediates(updated.connections,updated.dest);
    for(auto it: destination_to_intermediates){
        cout<<it.first<<":";
        for(auto it1: it.second){
            cout<<it1<<" ";
        }
        cout<<endl;
    }


    int attempts=10000;
    
    double avg_pck = 0;
    for(int i=0;i<attempts;i++){
        int transmissions=simulate_all_layers(updated.cost,updated.intermediate_layer,destination_to_intermediates,updated.forwarder_sets,updated.broadcast);
        avg_pck += transmissions;
        //cout<<endl;
    }
    avg_pck /= attempts;
    cout << "Average transmissions " << avg_pck;
}
