#ifndef PUBLIC_H
#define PUBLIC_H

enum EnMsgType{
    LOGIN_MSG=1,
    LOGIN_MSG_ACK,
    REG_MSG,
    REG_MSG_ACK,
    ONE_CHAT_MSG,
    ADD_FRIEND_MSG,

    CREATE_GROUP_MSG,
    ADD_GROUP_MSG,
    GROUP_CHAT_MSG,

    LOGINOUT_MSG,
    LOGINOUT_MSG_ACK,

    QUERY_HISTORY_MSG = 12,
    QUERY_HISTORY_MSG_ACK = 13,

    ONE_CHAT_MSG_ACK = 14
};

#endif
