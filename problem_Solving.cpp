#include<iostream>
#include<map>
#include<set>
#include<array>
#include<string>
#include<algorithm>
#include<vector>
#include<iterator>

using namespace std;

int main(){

int n ,x; cin>>n>>x;
map<int ,int>m;

for(int i=1;i<=n;i++){
int a;cin>>a;
if(m[x-a]){
    cout<<m[x-a]<<' '<< i ;
    return 0;
}
    m[a]=i;
}
cout<<"IMPOSSIBLE";
return 0;

}
