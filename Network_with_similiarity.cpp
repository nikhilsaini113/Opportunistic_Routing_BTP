#include <bits/stdc++.h>
#include<fstream>
using namespace std;
using lli = long long int;

struct Entry{
    vector<int> to, via;
    double cost;
    vector<pair<int, int>> route_taken;

    Entry(){

    }
};

std::ofstream final_costs("ans.txt");
std::ofstream file("output.txt"); //For logging purpose

vector<map<vector<int>, double>> J;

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

void print_regions(map<vector<int>, double> venn, string region_name, int start_node){
    file << "Printing numeric value of each region " << endl;
    file << region_name << " between link from " << start_node << " to " ;
    for(auto x : venn){
        if(x.first.size()==0) continue;
        for(auto v : x.first){
            file << v << ", ";
        }
        file << endl;
        file << " is " << x.second << endl;
    }
}

void print_routes(vector<vector<pair<int, int>>> result_combination){
    cout << "Possible assignments:\n";
    for (auto comb : result_combination) {
        for (auto p : comb) {
            cout << "(" << p.first << " -> " << p.second << ") ";
        }
        cout << "\n";
    }
}

Entry get_optimal_route(unordered_set<int> goal_nodes){
    Entry min;
    double cost = INT32_MAX;
    for(auto x : travel_costs[0]){
        if(x.to.size()==goal_nodes.size()){
            if(x.cost < cost){
                min = x;
                cost = x.cost;
            }
        }
    }
    return min;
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
    cout << "Route taken" << endl;
    for(auto x : e.route_taken){
        cout << x.first << " -> " << x.second << endl;
    }
    cout << "Cost : " << e.cost << endl << endl;
}

void print_2d_vec(vector<vector<Entry>> travel_costs){
    for(int i=0; i< travel_costs.size() ; i++){
        cout << "Table for " << i << endl;
        for(auto v : travel_costs[i]){
            print_entry(v);
        }
    }
}

void write_to_file(vector<vector<Entry>> travel_costs){
    final_costs << "-----------------------------------------" << endl;
    for(int i=0; i< travel_costs.size() ; i++){
        final_costs << "-----------------------------------------\n";
        final_costs << "           Costs for NODE " << i << "\n";
        final_costs << "-----------------------------------------\n";
            for(auto v : travel_costs[i]){
                final_costs << "To : ";
            for(auto t : v.to){
                final_costs << t << " " ;
            }
            final_costs << endl;
            final_costs << "Via : ";
            for(auto x : v.via){
                final_costs << x << " ";
            }
            final_costs << endl;
            if(v.cost == INT_MAX-1){
                final_costs << "Cost : " << "UNREACHABLE" << endl << endl;
            }
            else{
                final_costs << "Cost : " << v.cost << endl << endl;
            }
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

double union_minus(vector<int>& sent, vector<int>& minus, map<vector<int>, double> &intersection, map<vector<int>, double> &_union){
    double probability = 0;
    probability += intersection[sent]; // TODO: Fix this function // Fixed.

    for(auto b : minus){
        vector<int> pairwise;
        pairwise.insert(pairwise.end(), sent.begin(), sent.end());
        pairwise.push_back(b);
        sort(pairwise.begin(), pairwise.end());
        probability -= intersection[pairwise];
    }
    
    if(minus.size() == 2){
        vector<int> pairwise;
        pairwise.insert(pairwise.end(), sent.begin(), sent.end());
        pairwise.insert(pairwise.end(), minus.begin(), minus.end());
        sort(pairwise.begin(), pairwise.end());
        probability += intersection[pairwise];
    }
    return probability;
}

double get_region_probability(map<vector<int>, double> &intersection, map<vector<int>, double> &_union, int start_node, map<pair<int,int>,bool> iteration){
    vector<int> sent, minus;
    for(auto x : iteration){
        if(x.second)
            sent.push_back(x.first.second);
        else
            minus.push_back(x.first.second);
    }
    sort(sent.begin(), sent.end());
    sort(minus.begin(), minus.end());
    double probability;

    if(sent.empty())
        probability = 1-_union[minus];
    else if(minus.empty())
        probability = intersection[sent];
    else
        probability = union_minus(sent, minus, intersection, _union);
    
    return probability;
}

double calculate_cost(int start_node, vector<vector<int>> connections, vector<vector<int>> reverse_connections, map<pair<int,int>,double> cost, map<pair<int,int>,bool> iteration,int nodes, unordered_set<int> goal_nodes, map<vector<int>, double> &intersection,map<vector<int>, double> &_union){
    
    stack<int> s1;
    double ans = 0, path_temp=1 ,retransmisssion_factor=0;
    int node, prev_node;
    print_map(iteration);
    print_set(goal_nodes);
    path_temp *= get_region_probability(intersection, _union, start_node, iteration);
    if(start_node==2 && goal_nodes.size()==2){
        file << "Path Value is " << path_temp << endl;
    }
    // for(auto x: goal_nodes){
    //     s1.push(x);
    //     prev_node = x;
    //     int i=0;
    //     while(s1.size()){
    //         node = s1.top();
    //         cout << " Node is " << node << endl;
    //         s1.pop();

    //         if(iteration.count({node,prev_node}) && iteration[{node,prev_node}]){ //packet sent
    //             path_temp *= (1/cost[make_pair(node,prev_node)]);
    //         }
    //         else if(prev_node!=node)
    //             path_temp *= (1-(1/cost[make_pair(node,prev_node)])); //not sent

    //         prev_node = node;
    //         if(node == start_node) continue;
    //         for(auto _n : reverse_connections[node]){
    //             if(_n==start_node)
    //                 s1.push(_n);
    //         }
    //     }
    // }
    unordered_set<int> untraversed_goal_nodes = remove_traversed_goal_nodes(goal_nodes, reverse_connections, iteration);
    // cout << untraversed_goal_nodes.size() << " goal nodes left " << endl; 
    if(untraversed_goal_nodes.size()!=goal_nodes.size()){
        retransmisssion_factor = calculate_cost_over_all_iterations(start_node, connections, reverse_connections, cost, nodes, untraversed_goal_nodes);
    }
    ans = path_temp*(1+retransmisssion_factor);
    // cout << "Retrans is " << retransmisssion_factor << endl;
    return ans;
}

double calculate_numeric_intersection(map<vector<int>, double> &intersection, vector<int> temp, int start_node, map<pair<int,int>,double> cost){
    double intersection_value=0;
    if(temp.size()==3){
        double sum=0;
        for(int i=0; i<temp.size(); i++){
            for(int j=i; j<temp.size(); j++){
                if(i==j)
                    sum += (1/cost[{start_node, temp[i]}]);
                else{
                    file << "Subtracting " << intersection[vector<int>{temp[i],temp[j]}] << endl;
                    sum -= intersection[vector<int>{temp[i],temp[j]}];
                }
            }
        }
        sum *= J[start_node][temp];
        file << "Sum is " << sum << " J(A,B,C) is " << J[start_node][temp] << endl;
        intersection_value = sum/(1-J[start_node][temp]);
    }
    else{
        double sum=0;
        for(auto x : temp){
            sum += (1/cost[{start_node, x}]);
        }
        file << "Sum is " << sum << endl;
        sum *= J[start_node][temp];
        file << "MULTSum is " << sum << endl;
        file << "TEMP SIZE IS " << temp.size() << endl;
        intersection_value = sum/(1+J[start_node][temp]);
    }
    return intersection_value;
}

void construct_intersection(map<vector<int>, double> &intersection, vector<int> temp, vector<int> goal, int i, int start_node, map<pair<int,int>,double> cost){
    if(i==goal.size()){
        if(temp.size()==0)
            return;
        if(temp.size()==1){
            intersection.insert({temp,(1/cost[{start_node, temp[0]}])});
            return;
        }
        double intersection_value = calculate_numeric_intersection(intersection, temp, start_node, cost);
        intersection.insert({temp, intersection_value});
        return;
    }
    else{
        construct_intersection(intersection, temp, goal, i+1, start_node, cost);
        temp.push_back(goal[i]);
        construct_intersection(intersection, temp, goal, i+1, start_node, cost);
    }
}

double calculate_numeric_union(map<vector<int>, double> &_union, map<vector<int>, double> &intersection, vector<int> temp, int start_node, map<pair<int,int>,double> cost){
    double union_value=0;
    if(temp.size()==3){
        double sum=0;
        for(int i=0; i<temp.size(); i++){
            for(int j=i; j<temp.size(); j++){
                if(i==j)
                    sum += (1/cost[{start_node, temp[i]}]);
                else{
                    sum -= intersection[vector<int>{temp[i], temp[j]}];
                }
            }
        }
        sum += intersection[temp];
        union_value = sum;
    }
    else{
        double sum=0;
        for(auto x : temp){
            sum += (1/cost[{start_node, x}]);
        }
        sum -= intersection[temp];
        union_value = sum;
    }
    return union_value;
}


void construct_union(map<vector<int>, double> &_union, map<vector<int>, double> &intersection, vector<int> temp, vector<int> goal, int i, int start_node, map<pair<int,int>,double> cost){
    if(i==goal.size()){
        if(temp.size()==1){
            _union.insert({temp,(1/cost[{start_node, temp[0]}])});
            return;
        }
        double union_value = calculate_numeric_union(_union,intersection, temp, start_node, cost);
        _union.insert({temp, union_value});
        return;
    }
    else{
        construct_union(_union, intersection, temp, goal, i+1, start_node, cost);
        temp.push_back(goal[i]);
        construct_union(_union, intersection, temp , goal, i+1, start_node, cost);
    }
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
    // cout << "Power is " << power << endl;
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
        map<vector<int>, double> intersection, _union;
        vector<int> goal(goal_nodes.begin(), goal_nodes.end());
        sort(goal.begin(), goal.end());
        construct_intersection(intersection, vector<int>(), goal, 0, start_node, cost);
        construct_union(_union,intersection, vector<int>(), goal, 0, start_node, cost);

        print_regions(intersection, "Intersection", start_node);
        print_regions(_union, "Union", start_node);

        temp = calculate_cost(start_node,connections, reverse_connections,cost,iteration,nodes,goal_nodes, intersection, _union);
        unordered_set<int> untraveresed_goal_nodes = remove_traversed_goal_nodes(goal_nodes, reverse_connections, iteration);
        ans += temp;
        // cout << "Cost for term " <<bit_iterator << " is " << temp << endl;
        if(untraveresed_goal_nodes.size()==goal_nodes.size()){
            //subprobelem is same as current problem
            x_term += temp;
        }
        // cout << "X_term for term " <<bit_iterator << " is " << x_term << endl;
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

unordered_set<int> get_nodes_connected(vector<int> to, vector<vector<int>> &reverse_connections){
    unordered_set<int> connected_nodes;
    for(auto x : to){
        for(auto node : reverse_connections[x]){
            connected_nodes.insert(node);
        }
    }
    return connected_nodes;
}

unordered_set<int> get_unvisited_goal_nodes(int start_node, vector<vector<int>> connections,Entry e, map<pair<int,int>,bool> iter){
    unordered_set<int> goal_nodes(e.to.begin(), e.to.end());
    for(int i=0; i< e.via.size() ; i++){
        if(!iter[make_pair(start_node,e.via[i])])
            continue;
        for(int j=0; j<connections[e.via[i]].size() ; j++){
            if(goal_nodes.count(connections[e.via[i]][j]))
                goal_nodes.erase(connections[e.via[i]][j]);
        }
    }
    return goal_nodes;
}

double get_route_cost(int from, Entry e){
    for(auto v : travel_costs[from]){
        if(v.to==e.to){
            cout << "returning via cost " << e.cost << endl;
            return v.cost;
        }
    }
    return 0;
}

bool containsAll(vector<int>& a, vector<int>& b) {
    std::unordered_set<int> setA(a.begin(), a.end());

    for (int x : b) {
        if (setA.find(x) == setA.end()) {
            return false;
        }
    }
    return true;
}

double get_route_cost_via(int start_node, Entry e){
    double cost= INT_MAX;
    for(auto x : travel_costs[start_node]){
        if(x.to==e.to && containsAll(e.via, x.via)){
            cout << "Cost to reach via is " << x.cost << endl;
            cost = min(cost,x.cost);
        }
    }
    return cost;
}

double get_min_cost_for_route(vector<pair<int,int>> route){
    double ans=0;
    sort(route.begin(), route.end());
    for(auto it = route.begin(); it!=route.end() ; it++){
        int start = it->first;
        vector<int> dest_nodes;
        while(it!=route.end() && it->first == start){
            dest_nodes.push_back(it->second);
            it++;
        }
        sort(dest_nodes.begin(), dest_nodes.end());
        it--;
        Entry e;
        e.to = dest_nodes;
        // cout << start << " Will go to "<< endl;
        print_entry(e);
        ans += get_route_cost(start, e);
    }
    return ans;
}

double calculate_for_2hop(int start_node, vector<vector<int>> connections,  vector<vector<int>> reverse_connections, map<pair<int,int>,double> cost, int nodes, Entry e, map<pair<int,int>,bool> iter, vector<pair<int,int>> route_taken, map<vector<int>, double> intersection, map<vector<int>, double> _union){
    stack<int> st;
    double ans = 0, temp = 1, retransmission_cost = 0;
    int prev_node = start_node;
    temp *= get_region_probability(intersection, _union, start_node, iter);
    if(start_node==0 && e.via==vector<int>{2,3} && e.to==vector<int>{5}){
        file << "Path Tempu is " << temp << endl;
    }
    // for(auto node : e.via){
    //     st.push(node);
    // }
    // while(!st.empty()){
    //     int node = st.top();
    //     st.pop();
    //     if(iter.count(make_pair(start_node,node)) && iter[make_pair(start_node, node)])
    //         temp *= (1/cost[make_pair(start_node, node)]);
    //     else if(start_node!=node)
    //         temp *= (1-(1/cost[make_pair(start_node, node)]));

    //     // cout << "Processed node " << node << endl;
    // }
    unordered_set<int> unvisited_goal = get_unvisited_goal_nodes(start_node, connections, e, iter);
    // cout << "Unvisited nodes are " << endl;
    print_set(unvisited_goal);
    if(unvisited_goal.size()==e.to.size()){
        retransmission_cost = 0;
    }
    else{
        for(auto k : unvisited_goal){
            Entry entry;
            entry.to.push_back(k);
            entry.via = e.via;
            // cout << "Getting value for " << start_node << " to " << k << endl;
            print_entry(entry);
            retransmission_cost += get_route_cost_via(start_node, entry); //ex : 0 to 4 via {1,2}
        }
    }
    retransmission_cost += get_min_cost_for_route(route_taken);
    // for(auto x : route_taken){
    //     retransmission_cost += get_route_cost(x);
    // }
    // cout << "Temp : " << temp << endl;
    // cout << "Retr : " << 1+retransmission_cost << endl;
    // cout << "Returning " << temp*(1+retransmission_cost) << endl; 
    return temp*(1+retransmission_cost);
}

void backtrack(int index, vector<int>& to, unordered_map<int, vector<int>>& via_to_paths, unordered_map<int, vector<int>>& assignment, vector<vector<pair<int, int>>>& result) {
    if (index == to.size()) {
        vector<pair<int, int>> temp;
        for (const auto& p : assignment) {
            for (int to_node : p.second) {
                temp.push_back({p.first, to_node});
            }
        }
        result.push_back(temp);
        return;
    }
    int target = to[index];
    for (int via_node : via_to_paths[target]) {
        assignment[via_node].push_back(target);
        backtrack(index + 1, to, via_to_paths, assignment, result);
        assignment[via_node].pop_back();
        
        if (assignment[via_node].empty()) {
            assignment.erase(via_node);
        }
    }
}
vector<vector<pair<int, int>>> calculate_combinations(int start_node, Entry e, vector<vector<int>>& connections, vector<vector<int>>& reverse_connections) {
     unordered_map<int, vector<int>> via_to_paths; 
    for (int target : e.to) {
        for (int via_node : reverse_connections[target]) {
            if (find(e.via.begin(), e.via.end(), via_node) != e.via.end()) {
                via_to_paths[target].push_back(via_node);
            }
        }
    }
    vector<vector<pair<int, int>>> result;
    unordered_map<int, vector<int>> assignment; 
    backtrack(0, e.to, via_to_paths, assignment, result);
    return result;
}

double source_to_destination_cost(int start_node, vector<vector<int>> connections,  vector<vector<int>> reverse_connections, map<pair<int,int>,double> cost, int nodes, Entry &e, unordered_set<int> goal_nodes){
    lli power = binpow(2,e.via.size());
    lli bit_iter = 0;
    double x_term = 1;

    // cout << "E is" << endl;
    print_entry(e);
    double min_cost=0;
    vector<pair<int,int>> best_route;
    while(bit_iter < power){
        Entry sample_entry;
        map<pair<int,int>,bool> iter;
        unordered_set<int> goals(goal_nodes);
        lli mux = 1;
        for(int i=0; i<e.via.size() ; i++){
            iter.insert({{start_node, e.via[i]}, bit_iter & (mux << i)});//asthetic code is more important than correct code 
            if(bit_iter & (mux << i)){
                sample_entry.via.push_back(e.via[i]);
                for(auto goal_connected : connections[e.via[i]]){
                    if(goals.count(goal_connected)){
                        sample_entry.to.push_back(goal_connected);
                        goals.erase(goal_connected);
                    }
                }
            }
        }
        map<vector<int>, double> intersection, _union;
        sort(e.via.begin(), e.via.end());
        construct_intersection(intersection, vector<int>(), e.via, 0, start_node, cost);
        construct_union(_union,intersection, vector<int>(), e.via, 0, start_node, cost);

        print_regions(intersection, "Intersection", start_node);
        print_regions(_union, "Union", start_node);

        print_map(iter);            
        // cout << "Sample ent is" << endl;
        print_entry(sample_entry);
        double cost_this_iter=INT_MAX;
        vector<vector<pair<int, int>>> routes = calculate_combinations(start_node, sample_entry, connections, reverse_connections);
        print_routes(routes);
        // cout << "Routes available are "<< routes.size() << endl;
        for(auto r : routes){
            double c_temp = calculate_for_2hop(start_node, connections, reverse_connections, cost, nodes, e, iter, r, intersection, _union);
            // cout << "Value we got is " << c_temp << endl;
            unordered_set<int> unvisited_goal = get_unvisited_goal_nodes(start_node, connections, e, iter);
            // cout << "Unvis is" << endl;
            print_set(unvisited_goal);
            // cout << "Set size is " << unvisited_goal.size() << " E.to size is " << e.to.size() << endl;
            if(unvisited_goal.size()==e.to.size()){
                // cout << "Changed X_temp" << endl;
                x_term -= c_temp;
                // cout << "X_term is now " << x_term << endl;
            }
                if(c_temp < cost_this_iter){
                    cost_this_iter = c_temp;
                    best_route = r;
                }
        }
        if(cost_this_iter!=INT_MAX)min_cost += cost_this_iter;
        // cout << "X_term is " << x_term << " Cost is " << min_cost << endl;
        bit_iter++;
    }
    // cout << "Returning " << min_cost/(x_term) << endl;
    // return min_cost/(x_term);

    e.cost = min_cost/(x_term);
    e.route_taken = best_route;
}

bool reachable(Entry e, vector<vector<int>> &connections){
    unordered_set<int> dest(e.to.begin(), e.to.end());
    for(auto n : e.via){
        for(int i=0; i<connections[n].size(); i++){
            dest.erase(connections[n][i]);
        }
    }
    return dest.empty();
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
        unordered_set<int> goal_for_this_iter;
        for(int i=0; i<goal_nodes.size() ; i++){
            if(bit_it & (mux << i)){
                goal_for_this_iter.insert(goal[i]);
                e.to.push_back(goal[i]);
            }
        }
        unordered_set<int> leafs_connected = get_nodes_connected(e.to,reverse_connections);
        lli bit_it_leaf = 1, power_leaf = binpow(2, leafs_connected.size());
        vector<int> leafs(leafs_connected.begin(), leafs_connected.end());

        // cout << leafs.size() << endl;
        while(bit_it_leaf < power_leaf){
            for(int j=0; j<leafs.size(); j++){
                if(bit_it_leaf & (mux << j)){
                    e.via.push_back(leafs[j]);
                }
            }
            sort(e.via.begin(), e.via.end());
            sort(e.to.begin(), e.to.end());
            // cout << "For this iteration " << endl;
            print_entry(e);
            if(reachable(e,connections))
                source_to_destination_cost(0,connections, reverse_connections,cost, nodes, e, goal_for_this_iter);
            else
                e.cost = INT_MAX -1;    
            travel_costs[0].push_back(e);
            // cout << "Putting this in table" << endl;
            print_entry(e);
            e.via.clear();
            bit_it_leaf++;
        }
        bit_it++;
    }
    print_2d_vec(travel_costs);
}

int main(){
    
    std::ofstream clearFile("output.txt", std::ios::trunc);
    clearFile.close();

    int nodes = 7;
    travel_costs.resize(nodes);
    vector<vector<int>> connections(nodes), reverse_connections(nodes);
    //Connections must be in sorted order
    connections[0] = {1,2,3};
    connections[1] = {4};
    connections[2] = {4,5};
    connections[3] = {5,6};

    for(int i=0; i<nodes ; i++){
        for(int j=0; j<connections[i].size() ; j++){
            reverse_connections[connections[i][j]].push_back(i);
        }
    }
    print_graph(connections);
    print_graph(reverse_connections);
    map<pair<int,int>,double> cost;
    cost.insert({make_pair(0,1),2});
    cost.insert({make_pair(0,2),3});
    cost.insert({make_pair(0,3),4});
    cost.insert({make_pair(1,4),5});
    cost.insert({make_pair(2,4),4});
    cost.insert({make_pair(2,5),2});
    cost.insert({make_pair(3,5),6});
    cost.insert({make_pair(3,6),3});

    for(int i=0; i<nodes; i++){
        cost[make_pair(i,i)] = 0;
    }
    unordered_set<int> goal_nodes;
    goal_nodes.insert(4);
    goal_nodes.insert(5);
    goal_nodes.insert(6);
    J.resize(nodes-goal_nodes.size());
    for(int i=0; i<connections.size() ; i++){
        for(int j=0; j<connections[i].size(); j++){
            for(int k=j ; k<connections[i].size(); k++){
                if(k==j) continue;
                cout << "Enter Similarity for Links form " << i << " to " << connections[i][j] << " and " << connections[i][k] <<endl;
                cin >> J[i][vector<int>{connections[i][j],connections[i][k]}];
                file << "Filled in J " << i << " -> " << connections[i][j] << " and " << connections[i][k] << endl;
            }
        }
        if(connections[i].size() < 3) continue;
        cout << "Similiarity for all 3 links " << endl;
        cin >> J[i][connections[i]];
    }
    // double avg_cost = calculate_cost_over_all_iterations(0,connections, reverse_connections, cost, nodes, goal_nodes);
    // cout << "The packeting cost will be " << avg_cost;
    populate_table(connections, reverse_connections, cost, nodes, goal_nodes);
    Entry optimal_route = get_optimal_route(goal_nodes);
    cout << endl << "Optimal Route is " << endl;
    cout << "From 0 " << endl;
    print_entry(optimal_route);
    write_to_file(travel_costs);
}