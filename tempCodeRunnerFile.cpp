#include <iostream>
#include <vector>
#include <map>
#include <algorithm>
using namespace std;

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
// Function to generate all non-empty combinations of nodes
vector<vector<int>> generate_combinations(const vector<int>& nodes) {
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

// Main function to get IoU from user
void get_IoU_from_user(
        int start,
        vector<similarity_data> &broadcast,
        map<pair<int,int>, double>& connections
){
    vector<int> nodes;
    for (auto& p : connections) {
        if(p.first.first==start)
            nodes.push_back(p.first.second);
    }

    // Remove duplicates
    sort(nodes.begin(), nodes.end());
    nodes.erase(unique(nodes.begin(), nodes.end()), nodes.end());

    // Generate all combinations
    vector<vector<int>> all_combinations = generate_combinations(nodes);

    // Get IoU values from user
    for (auto& combo : all_combinations) {
        sort(combo.begin(),combo.end());
        double iou_val=0;
        if(combo.size()>1){
            cout << "Enter IoU for [";
            for (int i = 0; i < combo.size(); ++i) {
                cout << combo[i] << (i < combo.size() - 1 ? ", " : "");
            }
            cout << "]: ";
            cin >> iou_val;
            pair<double,double>p=compute_intersection_and_union_from_broadcast(start,combo,iou_val,broadcast);
            broadcast.push_back(similarity_data(start,combo, iou_val, p.first, p.second));
        }   
        else{
            for(auto it: connections){
                if(it.first.first==start && it.first.second==combo[0])iou_val=it.second;
            }
            //pair<double,double>p=compute_intersection_and_union(connections,combo,iou_val);
            broadcast.push_back(similarity_data(start,combo, iou_val, iou_val, iou_val));
        }
        //IoU[combo] = iou_val;
    }
}

void precompute_IoU(
    int start,
    vector<similarity_data> &broadcast,
    map<pair<int,int>, double>& connections
){
    vector<int> nodes;
    for (auto& p : connections) {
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
            // cout << "Enter IoU for [";
            // for (int i = 0; i < combo.size(); ++i) {
            //     cout << combo[i] << (i < combo.size() - 1 ? ", " : "");
            // }
            // cout << "]: ";
            // cin >> iou_val;
            // pair<double,double>p=compute_intersection_and_union_from_broadcast(start,combo,iou_val,broadcast);
            // broadcast.push_back(similarity_data(start,combo, iou_val, p.first, p.second));
        }   
        else{
                      
            for (auto& entry : broadcast) {
                if (start==entry.start && entry.dest == combo) {
                    entry.intersection=entry.IoU;
                    entry._union=entry.IoU;
                }
            }
            // //pair<double,double>p=compute_intersection_and_union(connections,combo,iou_val);
            // broadcast.push_back(similarity_data(start,combo, iou_val, iou_val, iou_val));
        }
        //IoU[combo] = iou_val;
    }
}

bool is_subset(const vector<int>& small, const vector<int>& large) {
    return includes(large.begin(), large.end(), small.begin(), small.end());
}

bool are_vectors_equal(const vector<int>& a, const vector<int>& b) {
    return a.size() == b.size() && equal(a.begin(), a.end(), b.begin());
}

// Generate all supersets of 'subset' using 'all_nodes'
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
            // cout<<entry.intersection<<"/";
            // for(auto it:subset){
            //     cout<<it<<" ";
            // }
            // cout<<endl;
            // for(auto it:entry.dest){
            //     cout<<it<<" ";
            // }
            // cout<<endl;
            // cout<<entry.start<<endl;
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
    const vector<similarity_data>& broadcast,
    const vector<int>& all_nodes
) {
    vector<vector<int>> all_subsets = generate_combinations(all_nodes);
    vector<double>probability_cdf;
    double sum = 0;
    probability_cdf.push_back(0.0);
    cout << "\n=== Probabilities of exactly these nodes receiving ===\n";
    for (const auto& subset : all_subsets) {
        double prob = probability_exactly_this_subset(start, subset, all_nodes, broadcast);
        sum +=prob;
        cout << "P([ ";
        for (int n : subset) cout << n << " ";
        double temp=probability_cdf.back()+prob;
        probability_cdf.push_back(temp);
        cout << "] only) = " << prob << "\n";
    }

    // Also include the case where no one receives
    // double sum = 0;
    // for (const auto& subset : all_subsets) {
    //     sum += probability_exactly_this_subset(start, subset, all_nodes, broadcast);
    // }
    for(auto &it: probability_cdf){
        it+=1.0-sum;
    }
    cout << "P([ ] none) = " << 1.0 - sum << "\n";

    return probability_cdf;
}

vector<double> get_cdf(
    int start,
    map<pair<int, int>,double> connections,
    vector<similarity_data> &broadcast
){
    vector<int> nodes;
    for (auto& p : connections) {
        if(p.first.first==start)
            nodes.push_back(p.first.second);
    }
    sort(nodes.begin(), nodes.end());

    // Now compute all exclusive probabilities
    vector<double> cdf=list_all_probabilities(start, broadcast, nodes);
    for(auto it:cdf){
        cout<<"it"<<it<<" ";
    }
    cout<<endl;
    return cdf;
}

int main() {
    map<pair<int, int>,double> connections = {
        {{0,1}, 0.6},
        {{0,2}, 0.5},
        {{0,3}, 0.5},
        {{1,4},0.2},
        {{2,4},0.6},
        {{2,5},0.4},
        {{3,5},0.3}
    };
    //vector<similarity_data> broadcast;
    vector<similarity_data> broadcast={
        {0,{1},connections[{0,1}]},
        {0,{2},connections[{0,2}]},
        {0,{1,2},0.375},
        {0,{3},connections[{0,3}]},
        {0,{1,3},0.375},
        {0,{2,3},0.25},
        {0,{1,2,3},0.1111111111},
        {1,{4},connections[{1,4}]},
        {2,{4},connections[{2,4}]},
        {2,{5},connections[{2,5}]},
        {2,{4,5},0.25},
        {3,{5},connections[{3,5}]},
    };
    map<int,bool>iou_check;
    for(auto it: connections){
        if(iou_check[it.first.first]==false){
        cout<<it.first.first<<"ooo";
        iou_check[it.first.first]=true;
        //get_IoU_from_user(it.first.first,broadcast,connections);
        precompute_IoU(it.first.first,broadcast,connections);
        }
    }

    cout << "\nCollected IoU values:\n";
    for (auto& it : broadcast) {
        vector<int>combo=it.dest;
        double val= it.IoU;
        cout << it.start<< "[ ";
        for (int n : combo) cout << n << " ";
        cout << "] = " << val << " "<< it.intersection << " "<< it._union << endl;
    }
    get_cdf(0,connections,broadcast);
    get_cdf(1,connections,broadcast);
    get_cdf(2,connections,broadcast);
    get_cdf(3,connections,broadcast);

    return 0;
}
