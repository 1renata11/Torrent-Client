#include "message.h"

std::string InttoBytes(int n)
{
    int n4=n&(256-1);
    int n3=n&(256*256-256);
    n3>>=8;
    int n2=n&(256*256*256-256*256);
    n2>>=16;
    int n1=n&(256*256*256*256-256*256*256);
    n1>>=24;
    std::string s;
    s+=char(n1);
    s+=char(n2);
    s+=char(n3);
    s+=char(n4);
    return s;
}


Message Message::Parse(const std::string& messageString)
{
    Message m;
    if(messageString.size()==0) {m.id=MessageId::KeepAlive; m.messageLength=0; m.payload=std::string(); return m;}
    if (messageString[0]==0)
    {
        m.id=MessageId::Choke;
        m.messageLength=1;
        m.payload=std::string();
    }
    if (messageString[0]==1)
    {
        m.id=MessageId::Unchoke;
        m.messageLength=1;
        m.payload=std::string();
    }
    if (messageString[0]==2)
    {
        m.id=MessageId::Interested;
        m.messageLength=1;
        m.payload=std::string();
    }
    if (messageString[0]==3)
    {
        m.id=MessageId::NotInterested;
        m.messageLength=1;
        m.payload=std::string();
    }
    if (messageString[0]==4)
    {
        m.id=MessageId::Have;
        m.messageLength=messageString.size();
        m.payload=messageString.substr(1);
    }
    if (messageString[0]==5)
    {
        m.id=MessageId::BitField;
        m.messageLength=messageString.size();
        m.payload=messageString.substr(1);
    }
    if (messageString[0]==6)
    {
        m.id=MessageId::Request;
        m.messageLength=messageString.size();
        m.payload=messageString.substr(1);
    }
    if (messageString[0]==7)
    {
        m.id=MessageId::Piece;
        m.messageLength=messageString.size();
        m.payload=messageString.substr(1);
    }
    if (messageString[0]==8)
    {
        m.id=MessageId::Request;
        m.messageLength=messageString.size();
        m.payload=messageString.substr(1);
    }
    if (messageString[0]==9)
    {
        m.id=MessageId::Port;
        m.messageLength=messageString.size();
        m.payload=messageString.substr(1);
    }
    return m;
}
Message Message::Init(MessageId id, const std::string& payload)
{
    Message m;
    if (id==MessageId::KeepAlive) {
        m.id=id;
        m.messageLength=0;
        m.payload={};
        return m;
    }
    m.messageLength=payload.size()+1;
    m.id=id;
    m.payload=payload;
    return m;
}
std::string Message::ToString() const
{
    std::string s;
    if (id==MessageId::KeepAlive) {
        s+= InttoBytes(0);
        return s;
    }
    std::string length=InttoBytes(payload.size()+1);
    s+=length;
    s += char(id);
    s += payload;
    return s;
}
