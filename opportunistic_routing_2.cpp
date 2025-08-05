#include <bits/stdc++.h>
using namespace std;
using lli = long long int;

struct Entry{
    vector<int> to, via;
    double cost;

    Entry(){

    }
};

vector<vector<Entry>> travel_costs;

map<vector<int>, double> average_packet_cost;

double calculate_cost_over_all_iterations(int start_node,vector<vector<int>> connections, vector<vector<int>> reverse_connections, map<pair<int, int>, double> cost, int nodes, unordered_set<int> goal_nodes);

lli binpow(lli a, lli b){
    if(b==0) return 1;
    lli ans = binpow(a,b/2);
    if(b%2==1){
        ans *= ans*a;
    }
    else{
        ans *= ans;
    }
    return ans;
}

void print_entry(Entry e){
    cout << "To : ";
    for(auto t : e.to){
        cout << t << " " ;
    }
    cout << endl;
    cout << "Via : ";
    for(auto x : e.via){
        cout << x << " ";
    }
    cout << endl;
    cout << "Cost : " << e.cost << endl;
}

void print_2d_vec(vector<vector<Entry>> travel_costs){
    for(int i=0; i< travel_costs.size() ; i++){
        cout << "Table for " << i << endl;
        for(auto v : travel_costs[i]){
            print_entry(v);
        }
    }
}

void print_map(map<pair<int,int>,bool> iteration){
    for(auto x : iteration){
        int from = x.first.first, to = x.first.second;
        cout << from << " to " << to << " is " << x.second << endl;
    }
    cout << "Print successful" << endl;
}

void print_set(unordered_set<int> goal_nodes){
    for(auto x : goal_nodes){
        cout << x << endl;
    }
}

void print_graph(vector<vector<int>> connections){
    for(int i=0; i<connections.size() ; i++){
        cout << i << " -> " ;
        for(int j=0; j<connections[i].size() ; j++){
            cout << connections[i][j] << " ";
        }
        cout << endl;
    }
}

unordered_set<int> remove_traversed_goal_nodes(unordered_set<int> goal_nodes, vector<vector<int>> reverse_connections, map<pair<int,int>,bool> iteration){
    unordered_set<int> goal_nodes_updated = goal_nodes;
    for(auto node : goal_nodes){
        for(auto link : reverse_connections[node]){
            if(iteration[make_pair(link,node)]){
                goal_nodes_updated.erase(node);
                break;
            }
        }
    }
    return goal_nodes_updated;
}


double calculate_cost(int start_node, vector<vector<int>> connections, vector<vector<int>> reverse_connections, map<pair<int,int>,double> cost, map<pair<int,int>,bool> iteration,int nodes, unordered_set<int> goal_nodes){
    
    stack<int> s1;
    double ans = 0, path_temp=1 ,retransmisssion_factor=0;
    int node, prev_node;
    print_map(iteration);
    print_set(goal_nodes);
    for(auto x: goal_nodes){
        s1.push(x);
        prev_node = x;
        int i=0;
        while(s1.size()){
            node = s1.top();
            cout << " Node is " << node << endl;
            s1.pop();

            if(iteration.count({node,prev_node}) && iteration[{node,prev_node}]){ //packet sent
                path_temp *= cost[make_pair(node,prev_node)];
            }
            else
                path_temp *= (1-cost[make_pair(node,prev_node)]); //not sent

            prev_node = node;
            // if(prev_node==start_node){
            //     //dest to source path traversed
            //     prev_node = x;
            // }
            if(node == start_node) continue;
            for(auto _n : reverse_connections[node]){
                if(_n==start_node)
                    s1.push(_n);
            }
        }
    }
    unordered_set<int> untraversed_goal_nodes = remove_traversed_goal_nodes(goal_nodes, reverse_connections, iteration);
    cout << untraversed_goal_nodes.size() << " goal nodes left " << endl; 
    if(untraversed_goal_nodes.size()!=goal_nodes.size()){
        retransmisssion_factor = calculate_cost_over_all_iterations(start_node, connections, reverse_connections, cost, nodes, untraversed_goal_nodes);
    }
    ans = path_temp*(1+retransmisssion_factor);
    cout << "Retrans is " << retransmisssion_factor << endl;
    return ans;
}

double calculate_cost_over_all_iterations(int start_node, vector<vector<int>> connections, vector<vector<int>> reverse_connections, map<pair<int,int>,double> cost,int nodes, unordered_set<int> goal_nodes){
    // vector<int> dp_key(goal_nodes.begin(),goal_nodes.end());
    // sort(dp_key.begin(), dp_key.end());
    // if(average_packet_cost.count(dp_key)){
    //     cout << "Value pre-calculated" << endl;
    //     return average_packet_cost[dp_key];
    // }
    if(goal_nodes.size()==0){
        return 0;
    }
    double ans=0, x_term=0, temp;
    lli power = binpow(2,goal_nodes.size());
    cout << "Power is " << power << endl;
    lli bit_iterator = 0;
    int mux =1;
    while(bit_iterator < power){
        map<pair<int,int>,bool> iteration;
        int shift=0;
        for(int i=0; i< connections[start_node].size() ; i++){
            if(goal_nodes.count(connections[start_node][i])){
                iteration.insert({{start_node,connections[start_node][i]},bit_iterator & (mux<<shift)});
                shift++;
                }
        }
        // print_map(iteration);
        temp = calculate_cost(start_node,connections, reverse_connections,cost,iteration,nodes,goal_nodes);
        unordered_set<int> untraveresed_goal_nodes = remove_traversed_goal_nodes(goal_nodes, reverse_connections, iteration);
        ans += temp;
        cout << "Cost for term " <<bit_iterator << " is " << temp << endl;
        if(untraveresed_goal_nodes.size()==goal_nodes.size()){
            //subprobelem is same as current problem
            x_term += temp;
        }
        cout << "X_term for term " <<bit_iterator << " is " << x_term << endl;
        bit_iterator++;
    }
    double average_cost = ans/(1-x_term);
    // average_packet_cost[dp_key] = average_cost;
    return average_cost;
}

bool traversable(int start_node, unordered_set<int> goal_nodes, vector<vector<int>> connections){
    for(int i=0; i<connections[start_node].size(); i++){
        if(goal_nodes.count(connections[start_node][i])){
            goal_nodes.erase(connections[start_node][i]);
        }
    }
    return goal_nodes.empty();
}

void populate_table(vector<vector<int>> connections,  vector<vector<int>> reverse_connections, map<pair<int,int>,double> cost,int nodes, unordered_set<int> goal_nodes){
    lli bit_it = 1; //iteration starts from 1
    lli power = binpow(2,goal_nodes.size());

    vector<int> goal(goal_nodes.begin(), goal_nodes.end());
    while(bit_it < power){
        Entry e;
        lli mux=1;
        unordered_set<int> goal_for_this_iter;
        for(int i=0; i<goal_nodes.size() ; i++){
            if(bit_it & (mux << i)){
                goal_for_this_iter.insert(goal[i]);
                e.to.push_back(goal[i]);
            }
            else{
            }
        }
        sort(e.to.begin() , e.to.end());
        for(int i=0; i<connections[0].size() ; i++){
            if(!traversable(connections[0][i], goal_for_this_iter, connections)){
                e.cost = INT_MAX-1;
            }
            else e.cost = calculate_cost_over_all_iterations(connections[0][i], connections, reverse_connections, cost, nodes, goal_for_this_iter);
           
            travel_costs[connections[0][i]].push_back(e);
        }
        bit_it++;
    }
    print_2d_vec(travel_costs);
    bit_it = 1;
    while(bit_it < power){
        Entry e;
        lli mux=1;
        lli bit_it_leaf = 0, power_leaf = binpow(2, connections[0].size());
        unordered_set<int> goal_for_this_iter;
        for(int i=0; i<goal_nodes.size() ; i++){
            if(bit_it & (mux << i)){
                goal_for_this_iter.insert(goal[i]);
                e.to.push_back(goal[i]);
            }
            else{
            }
        }
        while(bit_it_leaf < power_leaf){
            for(int j=0; j<connections[0].size(); j++){
                if(bit_it_leaf & (mux << j)){
                    e.via.push_back(connections[0][j]);
                }
            }
            bit_it_leaf++;
        }
        sort(e.via.begin(), e.via.end());
        sort(e.to.begin(), e.to.end());

        bit_it++;
    }
}

int main(){
    int nodes = 5;
    travel_costs.resize(nodes);
    vector<vector<int>> connections(nodes), reverse_connections(nodes);
    connections[0] = {1,2,3,4};
    // connections[1] = {4};
    // connections[2] = {4,5};
    // connections[3] = {5}
    ;
    for(int i=0; i<nodes ; i++){
        for(int j=0; j<connections[i].size() ; j++){
            reverse_connections[connections[i][j]].push_back(i);
        }
    }
    print_graph(connections);
    print_graph(reverse_connections);
    map<pair<int,int>,double> cost;
    cost.insert({make_pair(0,1),0.25});
    cost[make_pair(0,2)] = 0.33;
    cost.insert({make_pair(0,3),0.5});
    cost.insert({make_pair(0,4),0.67});
    // cost.insert({make_pair(0,3),0.2});
    // cost.insert({make_pair(1,4),0.4});
    // cost.insert({make_pair(2,4),0.33});
    // cost.insert({make_pair(2,5),0.5});
    // cost.insert({make_pair(3,5),0.3});

    for(int i=0; i<nodes; i++){
        cost[make_pair(i,i)] = 0;
    }
    unordered_set<int> goal_nodes;
    goal_nodes.insert(1);
    goal_nodes.insert(2);
    goal_nodes.insert(3);
    goal_nodes.insert(4);
    double avg_cost = calculate_cost_over_all_iterations(0,connections, reverse_connections, cost, nodes, goal_nodes);
    cout << "The packeting cost will be " << avg_cost;
    // populate_table(connections, reverse_connections, cost, nodes, goal_nodes);
}