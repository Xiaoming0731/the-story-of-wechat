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
    vector<Group> queryGroup(int userid);
    vector<int> queryGroupUsers(int userid,int groupid);
};

#endif