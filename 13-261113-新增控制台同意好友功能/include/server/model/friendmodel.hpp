#ifndef FRIENDMODEL_H
#define FRIENDMODEL_H

#include "user.hpp"
#include<vector>
using namespace std;
class FriendModel
{
public:
    void insert(int userid,int friendid);

    // 判断两人是否为好友（friend 表双向各存一行，查单向即可）
    bool isFriend(int userid, int friendid);

    vector<User> query(int userid);
};

#endif