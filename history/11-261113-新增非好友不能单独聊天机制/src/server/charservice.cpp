#include "chatservice.hpp"
#include "public.hpp"
#include <muduo/base/Logging.h>
#include "usermodel.hpp"
#include "offlinemessagemodel.hpp"
#include <vector>
using namespace std;
using namespace placeholders;

ChatService *ChatService::instance()
{
    static ChatService service;
    return &service;
}
ChatService::ChatService()
{
    _msgHandlerMap.emplace(LOGIN_MSG, std::bind(&ChatService::login, this, _1, _2, _3));
    _msgHandlerMap.emplace(REG_MSG, std::bind(&ChatService::reg, this, _1, _2, _3));
    _msgHandlerMap.emplace(ONE_CHAT_MSG, std::bind(&ChatService::oneChat, this, _1, _2, _3));
    _msgHandlerMap.emplace(ADD_FRIEND_MSG, std::bind(&ChatService::addFriend, this, _1, _2, _3));
    _msgHandlerMap.emplace(CREATE_GROUP_MSG, std::bind(&ChatService::createGroup, this, _1, _2, _3));
    _msgHandlerMap.emplace(ADD_GROUP_MSG, std::bind(&ChatService::addGroup, this, _1, _2, _3));
    _msgHandlerMap.emplace(GROUP_CHAT_MSG, std::bind(&ChatService::groupChat, this, _1, _2, _3));
    _msgHandlerMap.emplace(LOGINOUT_MSG, std::bind(&ChatService::loginout, this, _1, _2, _3));
    _msgHandlerMap.emplace(QUERY_HISTORY_MSG, std::bind(&ChatService::queryHistory, this, _1, _2, _3));

    if(_redis.connect())
    {
        _redis.init_notify_handler(std::bind(&ChatService::handleRedisSubscribeMessage,this,_1,_2));
    }
}

void ChatService::reset()
{
    _userModel.resetState();
}

MsgHandler ChatService::getHandler(int msgid)
{
    auto it = _msgHandlerMap.find(msgid);
    if (it == _msgHandlerMap.end())
    {
        return [&](const TcpConnectionPtr &conn, json &js, Timestamp time)
        {
            LOG_ERROR << "msgid  " << msgid << "can not find handler!";
        };
    }
    else
    {
        return _msgHandlerMap[msgid];
    }
}

void ChatService::login(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int id = js["id"];
    string pwd = js["password"];
    User user = _userModel.query(id);
    if (user.getId() == -1)
    {
        json response;
        response["msgid"] = LOGIN_MSG_ACK;
        response["errno"] = 1;
        response["errmsg"] = "用户不存在!";
        conn->send(response.dump());
    }
    else
    {
        if (user.getPwd() == pwd)
        {
            if (user.getState() == "online")
            {
                json response;
                response["msgid"] = LOGIN_MSG_ACK;
                response["errno"] = 3;
                response["errmsg"] = "该用户已登录!";
                conn->send(response.dump());
            }
            else
            {
                {
                    lock_guard<mutex> lock(_connMutex);
                    _userConnMap.insert({id, conn});
                }

                _redis.subscribe(id);
                user.setState("online");
                _userModel.updateState(user);


                json response;
                response["msgid"] = LOGIN_MSG_ACK;
                response["errno"] = 0;
                response["id"] = user.getId();
                response["name"] = user.getName();

                vector<string> vec = _offlineMsgModel.query(id);
                if (!vec.empty())
                {
                    response["offlinemsg"] = vec;
                    _offlineMsgModel.remove(id);
                }

                vector<User> uservec = _friendModel.query(id);
                if (!uservec.empty())
                {
                    vector<string> vec2;
                    for (User &user : uservec)
                    {
                        json js;
                        js["id"] = user.getId();
                        js["name"] = user.getName();
                        js["state"] = user.getState();
                        vec2.push_back(js.dump());
                    }
                    response["friends"] = vec2;
                }

                vector<Group> groupvec = _groupModel.queryGroup(id);
                if (!groupvec.empty())
                {
                    vector<string> vec3;
                    for (Group &group : groupvec)
                    {
                        json js;
                        js["id"] = group.getId();
                        js["groupname"] = group.getName();
                        js["groupdesc"] = group.getDesc();

                        vector<string> vec2;
                        for (GroupUser &user : group.getUsers())
                        {
                            json js1;
                            js1["id"] = user.getId();
                            js1["name"] = user.getName();
                            js1["state"] = user.getState();
                            js1["role"] = user.getRole();
                            vec2.push_back(js1.dump());
                        }
                        js["users"] = vec2;

                        vec3.push_back(js.dump());
                    }
                    response["groups"] = vec3;
                }
                conn->send(response.dump());
            }
        }
        else
        {

            json response;
            response["msgid"] = LOGIN_MSG_ACK;
            response["errno"] = 2;
            response["errmsg"] = "密码输入错误!";
            conn->send(response.dump());
        }
    }
}
void ChatService::reg(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    string name = js["name"];
    string pwd = js["password"];

    User user;
    user.setName(name);
    user.setPwd(pwd);
    bool state = _userModel.insert(user);
    if (state)
    {
        json response;
        response["msgid"] = REG_MSG_ACK;
        response["errno"] = 0;
        response["id"] = user.getId();
        conn->send(response.dump());
    }
    else
    {
        json response;
        response["msgid"] = REG_MSG_ACK;
        response["errno"] = 1;
        conn->send(response.dump());
    }
}

void ChatService::clientCloseException(const TcpConnectionPtr &conn)
{
    User user;
    {
        lock_guard<mutex> lock(_connMutex);
        for (auto it = _userConnMap.begin(); it != _userConnMap.end(); it++)
        {
            if (it->second == conn)
            {
                user.setId(it->first);
                _userConnMap.erase(it);
                break;
            }
        }
    }
    _redis.unsubscribe(user.getId());
    if (user.getId() != -1)
    {
        user.setState("offline");
        _userModel.updateState(user);
    }
}

void ChatService::oneChat(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int toid = js["to"];
    int fromid = js["id"];
    int type = js.value("type", 0);
    string content = js.value("msg", string());

    // 非好友不允许单聊：直接回错误，既不落库也不转发
    if (!_friendModel.isFriend(fromid, toid))
    {
        json response;
        response["msgid"] = ONE_CHAT_MSG_ACK;
        response["errno"] = 1;
        response["errmsg"] = "对方不是你的好友";
        response["to"] = toid;
        if (js.contains("seq"))
        {
            response["seq"] = js["seq"];
        }
        conn->send(response.dump());
        return;
    }

    // 先落库再转发，保证即使转发失败消息也不会丢
    _messageModel.insert(fromid, toid, 0, type, content);

    {
        lock_guard<mutex> lock(_connMutex);
        auto it = _userConnMap.find(toid);
        if (it != _userConnMap.end())
        {
            it->second->send(js.dump());
            return;
        }
    }
    User user=_userModel.query(toid);
    if(user.getState()=="online")
    {
        _redis.publish(toid,js.dump());
        return ;
    }
    _offlineMsgModel.insert(toid, js.dump());
}

void ChatService::addFriend(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userid = js["id"];
    int friendid = js["friendid"];

    _friendModel.insert(userid, friendid);
}
void ChatService::createGroup(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userid = js["id"];
    string name = js["groupname"];
    string desc = js["groupdesc"];

    Group group(-1, name, desc);
    if (_groupModel.createGroup(group))
    {
        _groupModel.addGroup(userid, group.getId(), "creator");
    }
}

void ChatService::addGroup(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userid = js["id"];
    int groupid = js["groupid"];
    _groupModel.addGroup(userid, groupid, "normal");
}
void ChatService::groupChat(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userid = js["id"];
    int groupid = js["groupid"];
    int type = js.value("type", 0);
    string content = js.value("msg", string());

    // 群聊先落库，to_id 填 0
    _messageModel.insert(userid, 0, groupid, type, content);

    vector<int> useridvec = _groupModel.queryGroupUsers(userid, groupid);
    lock_guard<mutex> lock(_connMutex);
    for (int id : useridvec)
    {
        auto it = _userConnMap.find(id);
        if (it != _userConnMap.end())
        {
            it->second->send(js.dump());
        }
        else
        {
            User user=_userModel.query(id);
            if(user.getState()=="online")
            {
                _redis.publish(id,js.dump());
            }
            else 
            {
                _offlineMsgModel.insert(id,js.dump());
            }
            
        }
    }
}

void ChatService::loginout(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userid = js["id"];

    {
        lock_guard<mutex> lock(_connMutex);
        auto it = _userConnMap.find(userid);
        if (it != _userConnMap.end())
        {
            _userConnMap.erase(it);
        }
    }
    _redis.unsubscribe(userid);

    User user;
    user.setId(userid);
    user.setState("offline");
    _userModel.updateState(user);

    json response;
    response["msgid"] = LOGINOUT_MSG_ACK;
    response["errno"] = 0;
    conn->send(response.dump());
}

void ChatService::handleRedisSubscribeMessage(int userid,string msg)
{
    json js=json::parse(msg.c_str());
    lock_guard<mutex> lock(_connMutex);
    auto it=_userConnMap.find(userid);
    if(it!=_userConnMap.end())
    {
        it->second->send(js.dump());
        return ;
    }
    _offlineMsgModel.insert(userid,msg);
}

void ChatService::queryHistory(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userid = js.value("id", 0);
    int friendid = js.value("friendid", 0);
    int groupid = js.value("groupid", 0);
    long long beforeId = js.value("before_id", 0LL);
    int limit = js.value("limit", 50);

    if (limit <= 0)
    {
        limit = 50;
    }
    if (limit > 200)
    {
        limit = 200;
    }

    json response;
    response["msgid"] = QUERY_HISTORY_MSG_ACK;

    if (userid <= 0 || (groupid <= 0 && friendid <= 0))
    {
        response["errno"] = 1;
        response["errmsg"] = "参数错误";
        conn->send(response.dump());
        return;
    }

    if (groupid > 0)
    {
        response["msgs"] = _messageModel.queryGroupHistory(groupid, beforeId, limit);
    }
    else
    {
        response["msgs"] = _messageModel.queryPrivateHistory(userid, friendid, beforeId, limit);
    }
    response["errno"] = 0;
    conn->send(response.dump());
}

/*
登录：
{"msgid":1,"id":1,"password":"123456"}
{"msgid":1,"id":2,"password":"333"}
{"msgid":1,"id":3,"password":"444"}

注册：
{"msgid":3,"name":"xiao liu","password":"333"}

发消息：
{"msgid":5,"id":1,"from":"xiao ming","to":2,"msg":"hello!"}
{"msgid":5,"id":1,"from":"xiao ming","to":2,"msg":"how are you!"}
{"msgid":5,"id":2,"from":"xiao liu","to":1,"msg":"how are you?"}
{"msgid":5,"id":2,"from":"xiao liu","to":1,"msg":"I'm ok,and you?"}

加好友：
{"msgid":6,"id":1,"friendid":2}
*/
