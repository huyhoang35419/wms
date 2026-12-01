#include "AuthService.h"
#include <algorithm>
#include <cctype>

static bool soDienThoaiHopLe(const std::string& sdt) {
    return sdt.size() == 10 && sdt[0] == '0' &&
        std::all_of(sdt.begin(), sdt.end(), [](unsigned char kyTu) {
            return std::isdigit(kyTu) != 0;
        });
}

static bool emailGmailHopLe(const std::string& email) {
    const std::string duoi = "@gmail.com";
    if (email.size() <= duoi.size()) return false;

    std::string emailThuong = email;
    std::transform(emailThuong.begin(), emailThuong.end(), emailThuong.begin(),
                   [](unsigned char kyTu) { return static_cast<char>(std::tolower(kyTu)); });
    if (emailThuong.compare(emailThuong.size() - duoi.size(), duoi.size(), duoi) != 0) return false;

    const std::string phanTruoc = emailThuong.substr(0, emailThuong.size() - duoi.size());
    return !phanTruoc.empty() && phanTruoc.find('@') == std::string::npos;
}

KetQuaXacThuc AuthService::dangNhap(const std::string& username, const std::string& password) {
    KetQuaXacThuc kq;
    kq.thanhCong = false;

    auto nd = csdl->timNguoiDung(username);
    if (!nd) {
        kq.thongBao = "Tài khoản không tồn tại trong hệ thống!";
        return kq;
    }

    if (!nd->kiemTraMatKhau(password)) {
        kq.thongBao = "Mật khẩu không chính xác!";
        return kq;
    }

    if (nd->layTrangThai() == "CHUA_KICH_HOAT") {
        kq.thongBao = "Tài khoản chưa được kích hoạt qua OTP!";
        return kq;
    }

    if (nd->layTrangThai() == "BI_KHOA") {
        kq.thongBao = "Tài khoản đã bị khóa bởi quản trị viên!";
        return kq;
    }

    kq.thanhCong = true;
    kq.thongBao = "Đăng nhập thành công!";
    kq.nguoiDung = nd;
    std::vector<unsigned char> randomToken(32);
    if (BCryptGenRandom(nullptr, randomToken.data(), static_cast<ULONG>(randomToken.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0) {
        kq.thanhCong = false;
        kq.nguoiDung.reset();
        kq.thongBao = "Không thể tạo phiên đăng nhập an toàn.";
        return kq;
    }
    kq.token = hexBytes(randomToken);
    {
        std::lock_guard<std::mutex> lock(mutexToken);
        tokenNguoiDung[kq.token] = nd->layMaNguoiDung();
    }
    return kq;
}

std::shared_ptr<NguoiDung> AuthService::timNguoiDungTheoToken(const std::string& token) {
    std::lock_guard<std::mutex> lock(mutexToken);
    auto it = tokenNguoiDung.find(token);
    if (it == tokenNguoiDung.end()) return nullptr;
    auto nd = csdl->timNguoiDungTheoMa(it->second);
    if (!nd || nd->layTrangThai() != "KICH_HOAT") {
        tokenNguoiDung.erase(it);
        return nullptr;
    }
    return nd;
}

KetQuaXacThuc AuthService::dangKy(const std::string& username, const std::string& password,
                                 const std::string& hoTen, const std::string& email, const std::string& sdt) {
    KetQuaXacThuc kq;
    kq.thanhCong = false;

    if (username.empty() || password.empty() || email.empty()) {
        kq.thongBao = "Vui lòng nhập đầy đủ tên đăng nhập, mật khẩu và email!";
        return kq;
    }

    if (!emailGmailHopLe(email)) {
        kq.thongBao = "Email phải là địa chỉ Gmail hợp lệ có đuôi @gmail.com!";
        return kq;
    }

    if (!soDienThoaiHopLe(sdt)) {
        kq.thongBao = "Số điện thoại phải có đúng 10 chữ số và bắt đầu bằng số 0!";
        return kq;
    }

    if (csdl->timNguoiDung(username)) {
        kq.thongBao = "Tên đăng nhập đã tồn tại trên hệ thống!";
        return kq;
    }

    if (csdl->timNguoiDungTheoEmail(email)) {
        kq.thongBao = "Địa chỉ email này đã được đăng ký!";
        return kq;
    }

    std::string maND = csdl->sinhMaNguoiDung();
    // Mặc định tài khoản mới tạo là khách hàng với trạng thái CHUA_KICH_HOAT để chờ OTP.
    auto khachMoi = std::make_shared<KhachHang>(maND, username, password, hoTen, email, sdt, 0.0);
    khachMoi->datTrangThai("CHUA_KICH_HOAT");

    // Chế độ mô phỏng in mã OTP ra bảng điều khiển máy chủ thay vì gửi email.
    std::string otp = OTPService::taoVaLuuOTP(email);
    if (!EmailService::guiEmail(email, "Mã xác thực OTP tài khoản WMS",
                           "Xin chào " + hoTen + ",\nMã OTP kích hoạt tài khoản của bạn là: " + otp + "\nMã có hiệu lực trong 5 phút.")) {
        kq.thongBao = "Không thể tạo mã OTP mô phỏng.";
        return kq;
    }
    if (!csdl->themNguoiDung(khachMoi)) {
        kq.thongBao = "Không thể tạo tài khoản!";
        return kq;
    }

    kq.thanhCong = true;
    kq.thongBao = "Đăng ký thành công! Mã OTP mô phỏng hiển thị trong cửa sổ máy chủ.";
    kq.nguoiDung = khachMoi;
    return kq;
}

bool AuthService::xacThucTaiKhoanOTP(const std::string& email, const std::string& otp, std::string& thongBao) {
    auto nd = csdl->timNguoiDungTheoEmail(email);
    if (!nd) {
        thongBao = "Không tìm thấy tài khoản có email này!";
        return false;
    }

    if (OTPService::xacThucOTP(email, otp)) {
        if (!csdl->datTrangThaiNguoiDung(nd->layMaNguoiDung(), "KICH_HOAT")) {
            thongBao = csdl->layLoiLuuGanNhat();
            if (thongBao.empty()) thongBao = "Không thể lưu trạng thái kích hoạt.";
            return false;
        }
        thongBao = "Kích hoạt tài khoản thành công! Bạn có thể đăng nhập ngay.";
        return true;
    } else {
        thongBao = "Mã OTP không đúng hoặc đã hết hạn (5 phút)!";
        return false;
    }
}

bool AuthService::yeuCauQuenMatKhau(const std::string& email, std::string& thongBao) {
    auto nd = csdl->timNguoiDungTheoEmail(email);
    if (!nd) {
        thongBao = "Không tìm thấy tài khoản có email: " + email;
        return false;
    }

    std::string otp = OTPService::taoVaLuuOTP(email);
    if (!EmailService::guiEmail(email, "Yêu cầu đặt lại mật khẩu hệ thống WMS",
                           "Xin chào " + nd->layHoTen() + ",\nMã OTP để đặt lại mật khẩu là: " + otp + "\nMã có hiệu lực trong 5 phút.")) {
        thongBao = "Không thể tạo mã OTP mô phỏng.";
        return false;
    }

    thongBao = "Mã OTP mô phỏng hiển thị trong cửa sổ máy chủ.";
    return true;
}

bool AuthService::datLaiMatKhau(const std::string& email, const std::string& otp, const std::string& matKhauMoi, std::string& thongBao) {
    auto nd = csdl->timNguoiDungTheoEmail(email);
    if (!nd) {
        thongBao = "Không tìm thấy tài khoản có email này!";
        return false;
    }

    if (matKhauMoi.empty()) {
        thongBao = "Mật khẩu mới không được để trống!";
        return false;
    }

    if (OTPService::xacThucOTP(email, otp)) {
        if (!csdl->datMatKhauNguoiDung(nd->layMaNguoiDung(), matKhauMoi)) {
            thongBao = csdl->layLoiLuuGanNhat();
            if (thongBao.empty()) thongBao = "Không thể lưu mật khẩu mới.";
            return false;
        }
        thongBao = "Đặt lại mật khẩu thành công! Bạn hãy đăng nhập lại.";
        return true;
    } else {
        thongBao = "Mã OTP không chính xác hoặc đã hết hạn!";
        return false;
    }
}

