#ifndef GROUPMODEL_H
#define GROUPMODLE_H

#include "group.hpp"
#include <string>
#include <vector>
using namespace std;


class GroupModel
{
public:
    bool createGroup(Group &group);
    void addGroup(int userid,int groupid,string role);
    // 判断 userid 是否在 groupid 对应的群里
    bool isMember(int userid,int groupid);
    vector<Group> queryGroup(int userid);
    vector<int> queryGroupUsers(int userid,int groupid);
};

#endif