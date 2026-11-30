#ifndef POP3_TYPES_H
#define POP3_TYPES_H

#include <string>

enum class POP3State {
    CLOSED,
    AUTHORIZATION,
    TRANSACTION,
    UPDATE
};

struct EmailInfo {
    int msgNumber = 0;
    std::string uid;
    long sizeOctets = 0;
    bool deleted = false;
    bool downloaded = false;
};

#endif 