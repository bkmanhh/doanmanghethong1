#include "pop3client.h"

#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <utility>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <chrono>

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

using namespace std;

static const unsigned int LINE_BUF = 8192;      // kich thuoc buffer doc 1 dong
static const char* INBOX_DIR       = "Inbox";   // thu muc luu file .eml
static const char* DEFAULT_PROMPT  = "pop3> ";
static const char* DEFAULT_PORT    = "110";

// ============================================================
//  Ham tien ich
// ============================================================

static string trim(const string& s)
{
    size_t b = 0, e = s.size();
    while (b < e && isspace((unsigned char)s[b])) b++;
    while (e > b && isspace((unsigned char)s[e - 1])) e--;
    return s.substr(b, e - b);
}

// parseCmd cua CLI co the them 1 tham so rong khi dong lenh co khoang trang o cuoi
static int realArgc(string argv[], int argc)
{
    while (argc > 0 && argv[argc - 1].empty()) argc--;
    return argc;
}

static bool parseMsgNumber(const string& s, int& n)
{
    if (s.empty() || s.size() > 9) return false;
    for (size_t i = 0; i < s.size(); i++)
        if (!isdigit((unsigned char)s[i])) return false;
    n = atoi(s.c_str());
    return n > 0;
}

// Nhap mat khau: moi ky tu go vao hien thanh dau '*', ho tro phim Backspace
static string readPassword(const string& prompt)
{
    string pw;
    cout << prompt << flush;
#ifdef _WIN32
    int ch;
    while ((ch = _getch()) != '\r' && ch != '\n')
    {
        if (ch == 3)                                // Ctrl+C: huy nhap
        {
            pw.clear();
            break;
        }
        else if (ch == 0 || ch == 224)              // phim dac biet (mui ten, F1...)
        {
            _getch();
        }
        else if (ch == '\b' || ch == 127)           // Backspace
        {
            if (!pw.empty())
            {
                pw.erase(pw.size() - 1);
                cout << "\b \b" << flush;
            }
        }
        else if (ch >= 32)
        {
            pw += (char)ch;
            cout << '*' << flush;
        }
    }
#else
    termios oldt, newt;
    if (tcgetattr(STDIN_FILENO, &oldt) == 0)
    {
        newt = oldt;
        newt.c_lflag &= ~(ECHO | ICANON);           // tat echo, doc tung ky tu
        newt.c_cc[VMIN] = 1;
        newt.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);

        char c;
        while (read(STDIN_FILENO, &c, 1) == 1 && c != '\n' && c != '\r')
        {
            if (c == 127 || c == '\b')              // Backspace
            {
                if (!pw.empty())
                {
                    pw.erase(pw.size() - 1);
                    cout << "\b \b" << flush;
                }
            }
            else if ((unsigned char)c >= 32)
            {
                pw += c;
                cout << '*' << flush;
            }
        }
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    }
    else
    {
        getline(cin, pw);                           // stdin khong phai terminal
    }
#endif
    cout << endl;
    return pw;
}

// ============================================================
//  Khoi tao / huy
// ============================================================

Pop3Client::Pop3Client() : CmdLineInterface(DEFAULT_PROMPT), storage(INBOX_DIR)
{
    state = POP3_DISCONNECTED;
    markedDeleted = 0;
    cmdDefaulID = 0;
    initCmd();
}

Pop3Client::~Pop3Client()
{
    if (state != POP3_DISCONNECTED)
        close();
}

void Pop3Client::initCmd()
{
    addCmd("help",     CLI_CAST(&Pop3Client::doHelp));
    addCmd("open",     CLI_CAST(&Pop3Client::doConnect));
    addCmd("login",    CLI_CAST(&Pop3Client::doLogin));
    addCmd("stat",     CLI_CAST(&Pop3Client::doStat));
    addCmd("list",     CLI_CAST(&Pop3Client::doList));
    addCmd("retr",     CLI_CAST(&Pop3Client::doDownload));
    addCmd("dele",     CLI_CAST(&Pop3Client::doDelete));
    addCmd("close",    CLI_CAST(&Pop3Client::doClose));
}

void Pop3Client::logoutIfNeeded()
{
    if (state != POP3_DISCONNECTED)
    {
        string dummy[1];
        doLogout(dummy, 0);
    }
}

// ============================================================
//  Ham ho tro giao thuc
// ============================================================

void Pop3Client::resetConnection()
{
    close();                    // TcpClient::close()
    state = POP3_DISCONNECTED;
    markedDeleted = 0;
    userName.clear();
    setCmdPrompt(DEFAULT_PROMPT);
}

void Pop3Client::connectionLost()
{
    cout << "Mat ket noi voi server (hoac het thoi gian cho phan hoi)\n";
    resetConnection();
}

// Doc 1 dong trang thai. 1: +OK, 0: -ERR, -1: loi ket noi
int Pop3Client::readStatus(string& text)
{
    char buf[LINE_BUF];
    int n = recvGetLine(buf, LINE_BUF);
    if (n <= 0)
    {
        text.clear();
        connectionLost();
        return -1;
    }
    string line(buf);
    if (line.compare(0, 3, "+OK") == 0)
    {
        text = trim(line.substr(3));
        return 1;
    }
    if (line.compare(0, 4, "-ERR") == 0)
        text = trim(line.substr(4));
    else
        text = line;
    return 0;
}

int Pop3Client::execCommand(const string& cmd, string& text)
{
    if (sendStringRequest(cmd + "\r\n") < 0)
    {
        connectionLost();
        return -1;
    }
    return readStatus(text);
}

bool Pop3Client::readMultiLine(const function<void(const string&)>& handler)
{
    char buf[LINE_BUF];
    while (true)
    {
        int n = recvGetLine(buf, LINE_BUF);
        if (n <= 0)
        {
            connectionLost();
            return false;
        }
        string line(buf);
        if (line == ".")            // ket thuc phan hoi nhieu dong
            return true;
        if (!line.empty() && line[0] == '.')
            line.erase(0, 1);       // bo dot-stuffing
        handler(line);
    }
}

bool Pop3Client::requireLogin()
{
    if (state == POP3_DISCONNECTED)
    {
        cout << "Chua ket noi toi server. Dung lenh: open <host> [port]\n";
        return false;
    }
    if (state == POP3_AUTHORIZATION)
    {
        cout << "Chua dang nhap. Dung lenh: login <user>\n";
        return false;
    }
    return true;
}

// ============================================================
//  Cac lenh
// ============================================================

void Pop3Client::doHelp(string argv[], int argc)
{
    cout << "Danh sach lenh:\n"
         << "  open <host> [port]  Ket noi POP3 server (mac dinh port 110)\n"
         << "  login <user>        Dang nhap (nhap user truoc, sau do nhap mat khau)\n"
         << "  stat                Xem so thu va tong dung luong (STAT)\n"
         << "  list                Xem danh sach email (LIST / UIDL)\n"
         << "  retr <stt>          Tai email ve thu muc " << INBOX_DIR << " (.eml)\n"
         << "  dele <stt>          Danh dau xoa email (DELE)\n"
         << "  close               Dong ket noi hien tai\n"
         << "  quit                Thoat chuong trinh (QUIT)\n"
         << "  help                Xem danh sach lenh\n";
}

// a) Ket noi toi server
void Pop3Client::doConnect(string argv[], int argc)
{
    argc = realArgc(argv, argc);
    if (argc < 2)
    {
        cout << "Cu phap: open <host> [port]\n";
        return;
    }
    if (state != POP3_DISCONNECTED)
    {
        cout << "Dang ket noi toi " << serverHost << ". Hay dung lenh close truoc.\n";
        return;
    }

    string host = argv[1];
    string port = (argc >= 3) ? argv[2] : DEFAULT_PORT;

    cout << "Dang ket noi toi " << host << ":" << port << " ...\n";
    bool ok = false;
    try
    {
        auto t0 = chrono::steady_clock::now();
        ok = open(host, port);      // TcpClient::open(const string&, const string&)
        if (ok)
        {
            chrono::duration<double, milli> ms = chrono::steady_clock::now() - t0;
            char info[64];
            snprintf(info, sizeof(info), "Thoi gian ket noi: %.2f ms", ms.count());
            cout << info << endl;
        }
    }
    catch (exception& e)            // vi du port khong hop le
    {
        cerr << e.what() << endl;
        ok = false;
    }
    if (!ok)
    {
        resetConnection();
        cout << "Khong the ket noi toi server\n";
        return;
    }

    localsocket.setTimeOut(30);     // toi da 30 giay cho moi lan doc

    // Server gui loi chao "+OK ..." ngay khi ket noi
    string text;
    int r = readStatus(text);
    if (r == 0)
    {
        cout << "Server tu choi ket noi: " << text << endl;
        resetConnection();
        return;
    }
    if (r < 0) return;

    serverHost = host;
    state = POP3_AUTHORIZATION;
    cout << "Ket noi thanh cong. Server: " << text << endl;
    cout << "Dung lenh login de dang nhap\n";
}

// b) Dang nhap
void Pop3Client::doLogin(string argv[], int argc)
{
    argc = realArgc(argv, argc);
    if (state == POP3_DISCONNECTED)
    {
        cout << "Chua ket noi toi server. Dung lenh: open <host> [port]\n";
        return;
    }
    if (state == POP3_TRANSACTION)
    {
        cout << "Da dang nhap voi tai khoan " << userName << ". Dung close de dong ket noi\n";
        return;
    }

    string user;
    if (argc >= 2)
        user = argv[1];
    else
    {
        cout << "Username: " << flush;
        getline(cin, user);
    }
    user = trim(user);
    if (user.empty())
    {
        cout << "Username khong duoc de trong\n";
        return;
    }
    string pass = readPassword("Password: ");

    string text;
    int r = execCommand("USER " + user, text);
    if (r != 1)
    {
        if (r == 0) cout << "Dang nhap that bai: " << text << endl;
        return;
    }
    r = execCommand("PASS " + pass, text);
    if (r == 1)
    {
        state = POP3_TRANSACTION;
        userName = user;
        markedDeleted = 0;
        setCmdPrompt("pop3 " + userName + "@" + serverHost + "> ");
        cout << "Dang nhap thanh cong\n";
    }
    else if (r == 0)
    {
        cout << "Dang nhap that bai: " << text << endl;
    }
}

// Xem so thu va tong dung luong hop thu
void Pop3Client::doStat(string argv[], int argc)
{
    if (!requireLogin()) return;

    string text;
    int r = execCommand("STAT", text);
    if (r == -1) return;                  // mat ket noi, da thong bao roi
    if (r == 0)
    {
        cout << "Loi: " << text << endl;
        return;
    }

    // Phan hoi: +OK <so thu> <tong so byte>
    istringstream iss(text);              // text da bo "+OK"
    unsigned long count, size;
    if (iss >> count >> size)
        cout << "Hop thu co " << count << " thu, " << size << " bytes\n";
    else
        cout << "Phan hoi STAT khong hop le: " << text << endl;
}

// c) Hien thi danh sach email dang bang
void Pop3Client::doList(string argv[], int argc)
{
    if (!requireLogin()) return;

    string text;

    // LIST -> so thu tu va kich thuoc
    int r = execCommand("LIST", text);
    if (r != 1)
    {
        if (r == 0) cout << "Loi: " << text << endl;
        return;
    }
    vector< pair<int, unsigned long> > mails;
    bool ok = readMultiLine([&](const string& line)
    {
        istringstream iss(line);
        int n;
        unsigned long size;
        if (iss >> n >> size)
            mails.push_back(make_pair(n, size));
    });
    if (!ok) return;

    // UIDL -> id (unique-id) cua tung thu
    map<int, string> uids;
    r = execCommand("UIDL", text);
    if (r == -1) return;
    if (r == 1)
    {
        ok = readMultiLine([&](const string& line)
        {
            istringstream iss(line);
            int n;
            string uid;
            if (iss >> n >> uid)
                uids[n] = uid;
        });
        if (!ok) return;
    }

    if (mails.empty())
    {
        cout << "Hop thu trong\n";
        return;
    }

    size_t idW = 2;
    unsigned long total = 0;
    for (size_t i = 0; i < mails.size(); i++)
    {
        map<int, string>::iterator it = uids.find(mails[i].first);
        if (it != uids.end()) idW = max(idW, it->second.size());
        total += mails[i].second;
    }

    string sep = "+" + string(7, '-') + "+" + string(idW + 2, '-') + "+" + string(16, '-') + "+";
    cout << sep << "\n";
    cout << "| " << left << setw(5) << "STT"
         << " | " << left << setw((int)idW) << "ID"
         << " | " << right << setw(14) << "Kich thuoc (B)" << " |\n";
    cout << sep << "\n";
    for (size_t i = 0; i < mails.size(); i++)
    {
        map<int, string>::iterator it = uids.find(mails[i].first);
        string uid = (it != uids.end()) ? it->second : "-";
        cout << "| " << right << setw(5) << mails[i].first
             << " | " << left << setw((int)idW) << uid
             << " | " << right << setw(14) << mails[i].second << " |\n";
    }
    cout << sep << "\n";
    cout << "Tong cong: " << mails.size() << " thu, " << total << " bytes\n";
}

// d) Tai 1 email va luu thanh file .eml trong thu muc Inbox
void Pop3Client::doDownload(string argv[], int argc)
{
    argc = realArgc(argv, argc);
    if (!requireLogin()) return;

    int n;
    if (argc < 2 || !parseMsgNumber(argv[1], n))
    {
        cout << "Cu phap: retr <so thu tu>\n";
        return;
    }

    // Lay id de dat ten file (neu server khong ho tro UIDL thi dung ten mac dinh)
    string text, uid;
    int r = execCommand("UIDL " + to_string(n), text);
    if (r == -1) return;
    if (r == 1)
    {
        istringstream iss(text);
        int num;
        iss >> num >> uid;
    }
    auto t0 = chrono::steady_clock::now();
    r = execCommand("RETR " + to_string(n), text);
    if (r != 1)
    {
        if (r == 0) cout << "Khong tai duoc thu " << n << ": " << text << endl;
        return;
    }

    // Doc toan bo noi dung email (doc het phan hoi de khong lech dong bo giao thuc)
    string data;
    bool ok = readMultiLine([&](const string& line)
    {
        data += line;
        data += "\r\n";
    });
    if (!ok) return;                        // mat ket noi giua chung, khong luu file do dang
    chrono::duration<double> sec = chrono::steady_clock::now() - t0;

    // Luu thanh Inbox/<id>.eml (khong co id thi dung mail_<stt>)
    string name = uid.empty() ? "mail_" + to_string(n) : uid;
    if (!storage.saveEmail(name, data))
    {
        cout << "Khong the luu email " << n << " vao thu muc " << INBOX_DIR << endl;
        return;
    }
    cout << "Da tai thu " << n << " ve file " << storage.getEmailFilePath(name)
         << " (" << data.size() << " bytes)\n";
    if (sec.count() > 0)
    {
        char info[96];
        snprintf(info, sizeof(info), "Thoi gian tai: %.3f s, toc do: %.2f KB/s",
                 sec.count(), data.size() / 1024.0 / sec.count());
        cout << info << endl;
    }
}

// e) Danh dau xoa 1 email
void Pop3Client::doDelete(string argv[], int argc)
{
    argc = realArgc(argv, argc);
    if (!requireLogin()) return;

    int n;
    if (argc < 2 || !parseMsgNumber(argv[1], n))
    {
        cout << "Cu phap: dele <so thu tu>\n";
        return;
    }

    string text;
    int r = execCommand("DELE " + to_string(n), text);
    if (r == 1)
    {
        markedDeleted++;
        cout << "Da danh dau xoa thu " << n
             << ". Thu se bi xoa that khi thoat chuong trinh (quit)\n";
    }
    else if (r == 0)
    {
        cout << "Khong danh dau xoa duoc thu " << n << ": " << text << endl;
    }
}

// close: dong ket noi hien tai (khong gui QUIT, cac thu danh dau xoa se KHONG bi xoa)
void Pop3Client::doClose(string argv[], int argc)
{
    if (state == POP3_DISCONNECTED)
    {
        cout << "Chua ket noi toi server\n";
        return;
    }
    if (markedDeleted > 0)
        cout << "Luu y: " << markedDeleted << " thu da danh dau xoa se khong bi xoa (chua gui QUIT)\n";
    resetConnection();
    cout << "Da dong ket noi\n";
}

// Gui QUIT (server xoa that cac thu da danh dau) roi ngat ket noi
void Pop3Client::doLogout(string argv[], int argc)
{
    if (state == POP3_DISCONNECTED)
    {
        cout << "Chua ket noi toi server\n";
        return;
    }

    bool wasLoggedIn = (state == POP3_TRANSACTION);
    int deleted = markedDeleted;

    string text;
    int r = execCommand("QUIT", text);
    if (r == 1)
    {
        cout << "Da dang xuat";
        if (wasLoggedIn && deleted > 0)
            cout << " (da xoa " << deleted << " thu tren server)";
        cout << "\n";
    }
    else if (r == 0)
    {
        cout << "Server bao loi khi dang xuat: " << text << endl;
    }
    resetConnection();
}