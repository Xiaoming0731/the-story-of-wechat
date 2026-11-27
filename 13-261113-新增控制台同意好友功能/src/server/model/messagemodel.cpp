#include "messagemodel.hpp"
#include "db.h"
#include "json.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
using json = nlohmann::json;

void MessageModel::insert(int fromid, int toid, int groupid, int type, const string &content)
{
    MySQL mysql;
    if (mysql.connect())
    {
        string escaped = mysql.escape(content);

        string sql = "insert into message(from_id,to_id,group_id,type,content) values(" +
                     to_string(fromid) + "," + to_string(toid) + "," + to_string(groupid) + "," +
                     to_string(type) + ",'" + escaped + "')";

        mysql.update(sql);
    }
}

vector<string> MessageModel::queryPrivateHistory(int userid, int friendid, long long beforeId, int limit)
{
    vector<string> vec;

    // 用数组下标游标分页，避免 LIMIT offset 越翻越慢
    string cursor = (beforeId > 0) ? (" and m.id < " + to_string(beforeId)) : "";

    char sql[2048] = {0};
    snprintf(sql, sizeof(sql),
             "select m.id,m.from_id,u.name,m.content,m.type,"
             "date_format(m.created_at,'%%Y-%%m-%%d %%H:%%i:%%s') "
             "from message m join user u on u.id=m.from_id "
             "where m.group_id=0 and ((m.from_id=%d and m.to_id=%d) or (m.from_id=%d and m.to_id=%d))"
             "%s order by m.id desc limit %d",
             userid, friendid, friendid, userid, cursor.c_str(), limit);

    MySQL mysql;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res)) != nullptr)
            {
                json msg;
                msg["mid"] = atoll(row[0]);   // 消息行 id，供客户端作为 before_id 游标
                msg["id"] = atoi(row[1]);
                msg["name"] = row[2] ? row[2] : "";
                msg["msg"] = row[3] ? row[3] : "";
                msg["type"] = atoi(row[4]);
                msg["time"] = row[5] ? row[5] : "";
                vec.push_back(msg.dump());
            }
            mysql_free_result(res);
        }
    }

    // 查询是倒序取最近 N 条，返回给客户端前转成正序
    reverse(vec.begin(), vec.end());
    return vec;
}

vector<string> MessageModel::queryGroupHistory(int groupid, long long beforeId, int limit)
{
    vector<string> vec;

    string cursor = (beforeId > 0) ? (" and m.id < " + to_string(beforeId)) : "";

    char sql[2048] = {0};
    snprintf(sql, sizeof(sql),
             "select m.id,m.from_id,u.name,m.content,m.type,"
             "date_format(m.created_at,'%%Y-%%m-%%d %%H:%%i:%%s') "
             "from message m join user u on u.id=m.from_id "
             "where m.group_id=%d%s order by m.id desc limit %d",
             groupid, cursor.c_str(), limit);

    MySQL mysql;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res)) != nullptr)
            {
                json msg;
                msg["mid"] = atoll(row[0]);
                msg["id"] = atoi(row[1]);
                msg["name"] = row[2] ? row[2] : "";
                msg["msg"] = row[3] ? row[3] : "";
                msg["type"] = atoi(row[4]);
                msg["time"] = row[5] ? row[5] : "";
                msg["groupid"] = groupid;
                vec.push_back(msg.dump());
            }
            mysql_free_result(res);
        }
    }

    reverse(vec.begin(), vec.end());
    return vec;
}
