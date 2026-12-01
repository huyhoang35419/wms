#ifndef EMAILSERVICE_H
#define EMAILSERVICE_H

#include <string>

class EmailService {
public:
    // Chế độ mô phỏng: in mã OTP ra bảng điều khiển máy chủ, không gửi email.
    static bool guiEmail(const std::string& denEmail, const std::string& tieuDe,
                         const std::string& noiDung);
};

#endif // EMAILSERVICE_H
