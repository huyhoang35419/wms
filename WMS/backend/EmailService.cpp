#include "EmailService.h"
#include <iostream>

bool EmailService::guiEmail(const std::string& denEmail, const std::string& tieuDe,
                            const std::string& noiDung) {
    std::cout << "========================================\n"
              << "[EMAIL MÔ PHỎNG] Mã OTP gửi đến: " << denEmail << '\n'
              << "TIÊU ĐỀ: " << tieuDe << '\n'
              << "NỘI DUNG: " << noiDung << '\n'
              << "========================================\n";
    return true;
}
