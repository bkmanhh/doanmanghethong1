#ifndef _POP3_CLIENT_H_
#define _POP3_CLIENT_H_

#include <string>
#include <functional>
#include "cli.h"
#include "tcpclient.h"
#include "email_storage.h"

// Trang thai cua phien lam viec POP3
enum Pop3State
{
    POP3_DISCONNECTED = 0,   // chua ket noi
    POP3_AUTHORIZATION,      // da ket noi, chua dang nhap
    POP3_TRANSACTION         // da dang nhap
};

/**
 *  POP3 client co giao dien command-line
 *  - ke thua CmdLineInterface: vong lap nhap lenh
 *  - ke thua TcpClient: ket noi TCP toi server
 */
class Pop3Client : public CmdLineInterface, public TcpClient
{
public:
    Pop3Client();
    ~Pop3Client();

    Pop3State getState() const { return state; }

    // Goi khi thoat chuong trinh: neu dang ket noi thi gui QUIT
    void logoutIfNeeded();

protected:
    virtual void initCmd();

private:
    Pop3State state;
    string    serverHost;
    string    userName;
    int       markedDeleted;   // so thu da danh dau xoa trong phien nay
    EmailStorage storage;      // luu email vao thu muc Inbox

    // ---- Cac lenh nguoi dung ----
    void doHelp(string argv[], int argc);
    void doConnect(string argv[], int argc);    // open  <host> [port]
    void doLogin(string argv[], int argc);      // login <user>
    void doList(string argv[], int argc);       // list
    void doDownload(string argv[], int argc);   // retr  <stt>
    void doDelete(string argv[], int argc);     // dele  <stt>
    void doClose(string argv[], int argc);      // close: dong ket noi hien tai
    void doLogout(string argv[], int argc);     // gui QUIT va ngat ket noi (dung khi quit)

    // ---- Ham ho tro giao thuc POP3 ----
    // Gui 1 lenh, doc dong trang thai.
    // Tra ve: 1 = +OK, 0 = -ERR, -1 = loi ket noi (da dong ket noi)
    int  execCommand(const string& cmd, string& text);
    int  readStatus(string& text);
    // Doc cac dong cho den dong ".", moi dong (da bo dot-stuffing) goi handler
    bool readMultiLine(const function<void(const string&)>& handler);
    bool requireLogin();
    void connectionLost();
    void resetConnection();
};

#endif // _POP3_CLIENT_H_
