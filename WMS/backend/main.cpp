#include <iostream>
#include <string>
#include <vector>
#include <limits>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <conio.h>
#include <utility>
#include <windows.h>
#include "CoSoDuLieu.h"
#include "AuthService.h"
#include "QuanLyBanHang.h"

static std::string nhapChuoi(const std::string& nhan);

static const char* MAU_TIEU_DE = "\x1b[96;1m";
static const char* MAU_DIEM_NHAN = "\x1b[92;1m";
static const char* MAU_CHON = "\x1b[30;46;1m";
static const char* MAU_NHO = "\x1b[90m";
static const char* MAU_RESET = "\x1b[0m";
static bool hoTroMau = false;
static size_t demKyTuUTF8(const std::string& chuoi);
static std::string catChuoi(const std::string& chuoi, size_t doDai);

static void khoiTaoTerminal() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE terminal = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD cheDo = 0;
    hoTroMau = GetConsoleMode(terminal, &cheDo) &&
        SetConsoleMode(terminal, cheDo | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}

static void xoaManHinh() {
    if (hoTroMau) std::cout << "\x1b[2J\x1b[H";
    else system("cls");
}

static void veMenu(const std::string& tieuDe,
                   const std::vector<std::pair<int, std::string>>& luaChon,
                   size_t dangChon, size_t soCot) {
    xoaManHinh();
    const size_t rongBang = 75;
    const size_t rongTrong = rongBang - 2;
    const size_t rongCot = rongTrong / soCot - 1;

    auto inVien = [&]() {
        if (hoTroMau) std::cout << MAU_NHO;
        std::cout << "+" << std::string(rongTrong, '-') << "+\n";
        if (hoTroMau) std::cout << MAU_RESET;
    };
    auto inDong = [&](const std::string& noiDung, const char* mau, bool canGiua = false) {
        std::string hienThi = catChuoi(noiDung, rongTrong - 2);
        size_t doDai = demKyTuUTF8(hienThi);
        size_t le = canGiua ? (rongTrong - doDai) / 2 : 2;
        size_t phai = rongTrong - le - doDai;
        std::cout << "| " << std::string(le - 1, ' ');
        if (hoTroMau) std::cout << mau;
        std::cout << hienThi;
        if (hoTroMau) std::cout << MAU_RESET;
        std::cout << std::string(phai, ' ') << "|\n";
    };
    auto inLogo = [&](const std::string& chuW, const std::string& chuM,
                      const std::string& chuS) {
        const size_t khoangCach = 3;
        size_t doDai = demKyTuUTF8(chuW) + khoangCach +
                       demKyTuUTF8(chuM) + khoangCach + demKyTuUTF8(chuS);
        size_t le = (rongTrong - doDai) / 2;
        std::cout << "|" << std::string(le, ' ');
        if (hoTroMau) std::cout << "\x1b[91;1m";
        std::cout << chuW;
        if (hoTroMau) std::cout << MAU_RESET << "\x1b[95;1m";
        std::cout << std::string(khoangCach, ' ') << chuM;
        if (hoTroMau) std::cout << MAU_RESET << MAU_TIEU_DE;
        std::cout << std::string(khoangCach, ' ') << chuS;
        if (hoTroMau) std::cout << MAU_RESET;
        std::cout << std::string(rongTrong - le - doDai, ' ') << "|\n";
    };

    inVien();
    inLogo("██╗    ██╗", "███╗   ███╗", "███████╗");
    inLogo("██║    ██║", "████╗ ████║", "██╔════╝");
    inLogo("██║ █╗ ██║", "██╔████╔██║", "███████╗");
    inLogo("██║███╗██║", "██║╚██╔╝██║", "╚════██║");
    inLogo("╚███╔███╔╝", "██║ ╚═╝ ██║", "███████║");
    inDong("WAREHOUSE MANAGEMENT SYSTEM", MAU_DIEM_NHAN, true);
    inDong("QUẢN LÝ KHO VÀ BÁN HÀNG", MAU_NHO, true);
    inVien();
    inDong(tieuDe, MAU_TIEU_DE, true);
    inVien();

    for (size_t batDau = 0; batDau < luaChon.size(); batDau += soCot) {
        std::cout << "|";
        for (size_t cot = 0; cot < soCot; ++cot) {
            size_t viTri = batDau + cot;
            std::string o;
            if (viTri < luaChon.size()) {
                o = (viTri == dangChon ? "  > " : "    ") +
                    std::string("[") + std::to_string(luaChon[viTri].first) +
                    "] " + luaChon[viTri].second;
                o = catChuoi(o, rongCot);
            }
            size_t doDai = demKyTuUTF8(o);
            if (hoTroMau && viTri == dangChon) std::cout << MAU_CHON;
            std::cout << " " << o
                      << std::string(doDai < rongCot ? rongCot - doDai : 0, ' ');
            if (hoTroMau) std::cout << MAU_RESET;
            std::cout << "|";
        }
        std::cout << "\n";
    }

    inVien();
    if (hoTroMau) std::cout << MAU_NHO;
    std::cout << "  Mũi tên di chuyển  |  Enter chọn  |  Phím số truy cập nhanh  |  Esc quay lại/thoát\n";
    if (hoTroMau) std::cout << MAU_RESET;
    std::cout << std::flush;
}

static int chonMenu(const std::string& tieuDe,
                    const std::vector<std::pair<int, std::string>>& luaChon,
                    size_t soCot = 1) {
    if (luaChon.empty()) return 0;
    size_t dangChon = 0;
    soCot = std::max<size_t>(1, soCot);

    while (true) {
        veMenu(tieuDe, luaChon, dangChon, soCot);
        int phim = _getch();
        if (phim == 0 || phim == 224) {
            int phimMuiTen = _getch();
            size_t cot = dangChon % soCot;
            size_t hang = dangChon / soCot;
            if (phimMuiTen == 72 && hang > 0) {
                dangChon = (hang - 1) * soCot + cot;
                if (dangChon >= luaChon.size()) dangChon = luaChon.size() - 1;
            } else if (phimMuiTen == 80 && (hang + 1) * soCot < luaChon.size()) {
                dangChon = (hang + 1) * soCot + cot;
                if (dangChon >= luaChon.size()) dangChon = luaChon.size() - 1;
            } else if (phimMuiTen == 75 && cot > 0) {
                --dangChon;
            } else if (phimMuiTen == 77 && cot + 1 < soCot &&
                       hang * soCot + cot + 1 < luaChon.size()) {
                ++dangChon;
            }
            continue;
        }
        if (phim == 13) return luaChon[dangChon].first;
        if (phim == 27) {
            for (const auto& muc : luaChon) {
                if (muc.first == 0) return 0;
            }
        }
        if (phim >= '0' && phim <= '9') {
            int so = phim - '0';
            for (const auto& muc : luaChon) {
                if (muc.first == so) return so;
            }
        }
    }
}

static void nhanEnterDeTiepTuc() {
    std::cout << "\nNhan Enter de tiep tuc...";
    std::string boQua;
    std::getline(std::cin, boQua);
}

static bool emailGmailHopLe(const std::string& email) {
    std::string thuong = email;
    std::transform(thuong.begin(), thuong.end(), thuong.begin(),
                   [](unsigned char kyTu) { return static_cast<char>(std::tolower(kyTu)); });
    const std::string duoi = "@gmail.com";
    if (thuong.size() <= duoi.size()) return false;
    if (thuong.compare(thuong.size() - duoi.size(), duoi.size(), duoi) != 0) return false;
    std::string ten = thuong.substr(0, thuong.size() - duoi.size());
    return !ten.empty() && ten.find('@') == std::string::npos;
}

static void dangKyTaiKhoan(AuthService& auth) {
    std::string hoTen = nhapChuoi("Ho va ten: ");
    std::string user = nhapChuoi("Ten dang nhap: ");
    std::string email = nhapChuoi("Email (@gmail.com): ");
    if (!emailGmailHopLe(email)) {
        std::cout << "Email phai co dung dinh dang ...@gmail.com!\n";
        return;
    }
    std::string sdt = nhapChuoi("So dien thoai (10 chu so, bat dau bang 0): ");
    std::string pass = nhapChuoi("Mat khau: ");
    KetQuaXacThuc kq = auth.dangKy(user, pass, hoTen, email, sdt);
    std::cout << (kq.thanhCong ? "Dang ky thanh cong!\n" : "Dang ky that bai: " + kq.thongBao + "\n");
}

static void xacThucOTP(AuthService& auth) {
    std::string email = nhapChuoi("Email da dang ky: ");
    std::string otp = nhapChuoi("Ma OTP (6 chu so): ");
    std::string thongBao;
    bool thanhCong = auth.xacThucTaiKhoanOTP(email, otp, thongBao);
    std::cout << (thanhCong ? "Xac thuc thanh cong! Tai khoan da duoc kich hoat.\n"
                            : "Xac thuc that bai: " + thongBao + "\n");
}

static void quenMatKhau(AuthService& auth) {
    std::string email = nhapChuoi("Email Gmail da dang ky: ");
    std::string thongBao;
    bool thanhCong = auth.yeuCauQuenMatKhau(email, thongBao);
    std::cout << (thanhCong ? "Da tao ma OTP khoi phuc. Hay chon 'Dat lai mat khau'.\n"
                            : "That bai: " + thongBao + "\n");
}

static void datLaiMatKhau(AuthService& auth) {
    std::string email = nhapChuoi("Email Gmail da dang ky: ");
    std::string otp = nhapChuoi("Ma OTP (6 chu so): ");
    std::string matKhauMoi = nhapChuoi("Mat khau moi: ");
    std::string thongBao;
    bool thanhCong = auth.datLaiMatKhau(email, otp, matKhauMoi, thongBao);
    std::cout << (thanhCong ? "Dat lai mat khau thanh cong!\n"
                            : "Dat lai mat khau that bai: " + thongBao + "\n");
}

static std::string nhapChuoi(const std::string& nhan) {
    std::cout << nhan;
    std::string giaTri;
    std::getline(std::cin, giaTri);
    return giaTri;
}

static int nhapSoNguyen(const std::string& nhan) {
    while (true) {
        std::cout << nhan;
        std::string chuoi;
        std::getline(std::cin, chuoi);
        try {
            return std::stoi(chuoi);
        } catch (...) {
            std::cout << "Vui lòng nhập số nguyên hợp lệ!\n";
        }
    }
}

static double nhapSoThuc(const std::string& nhan) {
    while (true) {
        std::cout << nhan;
        std::string chuoi;
        std::getline(std::cin, chuoi);
        try {
            return std::stod(chuoi);
        } catch (...) {
            std::cout << "Vui lòng nhập số hợp lệ!\n";
        }
    }
}

static size_t demKyTuUTF8(const std::string& chuoi) {
    size_t dem = 0;
    for (unsigned char kyTu : chuoi) {
        if ((kyTu & 0xC0) != 0x80) ++dem;
    }
    return dem;
}

static std::string catChuoi(const std::string& chuoi, size_t doDai) {
    if (demKyTuUTF8(chuoi) <= doDai) return chuoi;
    if (doDai <= 3) return chuoi.substr(0, doDai);

    size_t dem = 0;
    size_t viTri = 0;
    while (viTri < chuoi.size() && dem < doDai - 3) {
        unsigned char kyTu = static_cast<unsigned char>(chuoi[viTri]);
        if ((kyTu & 0xC0) == 0x80) {
            ++viTri;
            continue;
        }
        if ((kyTu & 0x80) == 0) viTri += 1;
        else if ((kyTu & 0xE0) == 0xC0) viTri += 2;
        else if ((kyTu & 0xF0) == 0xE0) viTri += 3;
        else viTri += 4;
        ++dem;
    }
    return chuoi.substr(0, viTri) + "...";
}

static std::string canTrai(const std::string& chuoi, size_t doRong) {
    size_t kyTu = demKyTuUTF8(chuoi);
    return chuoi + std::string(kyTu < doRong ? doRong - kyTu : 0, ' ');
}

static std::string canPhai(const std::string& chuoi, size_t doRong) {
    size_t kyTu = demKyTuUTF8(chuoi);
    return std::string(kyTu < doRong ? doRong - kyTu : 0, ' ') + chuoi;
}

static void xemSanPham(const std::shared_ptr<CoSoDuLieu>& csdl) {
    if (hoTroMau) std::cout << MAU_TIEU_DE;
    std::cout << "\nDANH SÁCH SẢN PHẨM\n";
    if (hoTroMau) std::cout << MAU_RESET << MAU_TIEU_DE;
    std::cout << "| " << canTrai("Mã", 6)
              << "| " << canTrai("Tên sản phẩm", 40)
              << "| " << canPhai("Giá bán", 12)
              << "| " << canPhai("Tồn kho", 9)
              << "| " << canTrai("Vị trí", 18) << "|\n";
    if (hoTroMau) std::cout << MAU_RESET << MAU_NHO;
    std::cout << "|" << std::string(7, '-')
              << "|" << std::string(41, '-')
              << "|" << std::string(13, '-')
              << "|" << std::string(10, '-')
              << "|" << std::string(19, '-') << "|\n";
    if (hoTroMau) std::cout << MAU_RESET;
    for (const auto& sp : csdl->layDanhSachSanPham()) {
        std::cout << "| " << canTrai(sp->layMaSP(), 6)
                  << "| " << canTrai(catChuoi(sp->layTenSP(), 40), 40)
                  << "| " << canPhai(std::to_string(static_cast<long long>(sp->layGiaBan())), 12)
                  << "| " << canPhai(std::to_string(static_cast<long long>(sp->laySoLuongTon())), 9)
                  << "| " << canTrai(catChuoi(sp->layViTriKho(), 18), 18) << "|\n";
    }
}

static void xemHoaDon(const std::shared_ptr<CoSoDuLieu>& csdl,
                      const std::shared_ptr<NguoiDung>& nguoiDung) {
    std::cout << "\nDANH SACH HOA DON\n";
    for (const auto& hd : csdl->layDanhSachHoaDon()) {
        if (nguoiDung->layVaiTro() == VaiTro::KHACH_HANG &&
            hd->layMaKhachHang() != nguoiDung->layMaNguoiDung()) continue;
        std::cout << hd->layMaHoaDon() << " | " << hd->layNgayTao()
                  << " | " << hd->layTrangThaiDon()
                  << " | " << hd->layTrangThaiThanhToan()
                  << " | Tong: " << hd->layTongTienThanhToan() << " VND\n";
    }
}

static void datHang(const std::shared_ptr<CoSoDuLieu>& csdl,
                    const std::shared_ptr<NguoiDung>& nguoiDung) {
    xemSanPham(csdl);
    std::vector<MonHangDatMua> gio;
    while (true) {
        std::string ma = nhapChuoi("\nNhap ma san pham (Enter de hoan tat): ");
        if (ma.empty()) break;
        if (!csdl->timSanPhamTheoMa(ma)) {
            std::cout << "Khong tim thay san pham!\n";
            continue;
        }
        double soLuong = nhapSoThuc("Nhap so luong: ");
        gio.push_back({ma, soLuong});
    }
    if (gio.empty()) {
        std::cout << "Chua co san pham nao trong don!\n";
        return;
    }

    std::string diaChi = nhapChuoi("Dia chi giao hang: ");
    int hinhThuc = chonMenu("HÌNH THỨC THANH TOÁN", {
        {1, "Tiền mặt"}, {2, "Chuyển khoản"}
    });
    std::string pttt = hinhThuc == 2 ? "CHUYEN_KHOAN" : "TIEN_MAT";
    std::string ghiChu = nhapChuoi("Ghi chu (Enter neu khong co): ");

    QuanLyBanHang quanLy(csdl);
    std::string maHoaDon, thongBao;
    bool thanhCong = quanLy.taoDonHangMoi(
        nguoiDung->layMaNguoiDung(), nguoiDung->layHoTen(), nguoiDung->laySoDienThoai(),
        diaChi, gio, "VAT_10", pttt, ghiChu, maHoaDon, thongBao);
    std::cout << (thanhCong ? "Dat hang thanh cong! Ma hoa don: " + maHoaDon
                            : "Dat hang that bai: " + thongBao) << "\n";
}

static void quanLyNguoiDung(const std::shared_ptr<CoSoDuLieu>& csdl) {
    while (true) {
        int luaChon = chonMenu("QUẢN LÝ NGƯỜI DÙNG", {
            {1, "Xem danh sách"}, {2, "Thêm người dùng"},
            {3, "Khóa / mở khóa"}, {4, "Xóa người dùng"}, {0, "Quay lại"}
        });
        if (luaChon == 0) break;
        if (luaChon == 1) {
            for (const auto& nd : csdl->layDanhSachNguoiDung()) {
                std::cout << nd->layMaNguoiDung() << " | " << nd->layTenDangNhap()
                          << " | " << nd->layHoTen() << " | " << nd->layTenVaiTro()
                          << " | " << nd->layTrangThai() << "\n";
            }
        } else if (luaChon == 2) {
            std::string ma = csdl->sinhMaNguoiDung();
            std::string user = nhapChuoi("Ten dang nhap: ");
            std::string pass = nhapChuoi("Mat khau: ");
            std::string hoTen = nhapChuoi("Ho ten: ");
            std::string email = nhapChuoi("Email (@gmail.com): ");
            std::string sdt = nhapChuoi("So dien thoai: ");
            int role = chonMenu("CHỌN VAI TRÒ", {
                {1, "Quản trị viên"}, {2, "Quản lý kho"},
                {3, "Nhân viên bán hàng"}, {4, "Khách hàng"}
            });
            std::shared_ptr<NguoiDung> nd;
            if (role == 1) nd = std::make_shared<QuanTriVien>(ma, user, pass, hoTen, email, sdt);
            else if (role == 2) nd = std::make_shared<NguoiQuanLyKho>(ma, user, pass, hoTen, email, sdt);
            else if (role == 3) nd = std::make_shared<NhanVienBanHang>(ma, user, pass, hoTen, email, sdt);
            else nd = std::make_shared<KhachHang>(ma, user, pass, hoTen, email, sdt, 0);
            std::cout << (csdl->themNguoiDung(nd) ? "Them thanh cong!\n" : "Ten dang nhap hoac email da ton tai!\n");
        } else if (luaChon == 3) {
            std::string ma = nhapChuoi("Ma nguoi dung: ");
            auto nd = csdl->timNguoiDungTheoMa(ma);
            if (!nd) std::cout << "Khong tim thay nguoi dung!\n";
            else {
                std::string trangThai = nd->layTrangThai() == "KICH_HOAT" ? "BI_KHOA" : "KICH_HOAT";
                std::cout << (csdl->datTrangThaiNguoiDung(ma, trangThai) ? "Da cap nhat trang thai!\n" : "Cap nhat that bai!\n");
            }
        } else if (luaChon == 4) {
            std::string ma = nhapChuoi("Ma nguoi dung can xoa: ");
            std::cout << (csdl->xoaNguoiDung(ma) ? "Da xoa!\n" : "Khong the xoa!\n");
        }
        nhanEnterDeTiepTuc();
    }
}

static void quanLyKho(const std::shared_ptr<CoSoDuLieu>& csdl,
                      const std::shared_ptr<NguoiDung>& nguoiDung) {
    while (true) {
        int luaChon = chonMenu("QUẢN LÝ KHO", {
            {1, "Xem tồn kho"}, {2, "Nhập kho"},
            {3, "Duyệt phiếu nhập"}, {4, "Giao dịch kho"},
            {5, "Xem cảnh báo"}, {0, "Quay lại"}
        });
        if (luaChon == 0) break;
        if (luaChon == 1) xemSanPham(csdl);
        else if (luaChon == 2) {
            std::string nhaCungCap = nhapChuoi("Ten nha cung cap: ");
            std::string ghiChu = nhapChuoi("Ghi chu: ");
            PhieuNhapKho phieu(csdl->sinhMaPhieuNhap(), ngayHienTaiISO(),
                               nhaCungCap, nguoiDung->layHoTen(), ghiChu);
            while (true) {
                std::string ma = nhapChuoi("Ma san pham (Enter de hoan tat): ");
                if (ma.empty()) break;
                auto sp = csdl->timSanPhamTheoMa(ma);
                if (!sp) {
                    std::cout << "Khong tim thay san pham!\n";
                    continue;
                }
                double soLuong = nhapSoThuc("So luong: ");
                double giaNhap = nhapSoThuc("Don gia nhap: ");
                ChiTietNhapKho ct;
                ct.maChiTiet = "CT_" + phieu.layMaPhieu();
                ct.maPhieu = phieu.layMaPhieu();
                ct.maSP = sp->layMaSP();
                ct.tenSP = sp->layTenSP();
                ct.soLuong = soLuong;
                ct.donGiaNhap = giaNhap;
                ct.thanhTien = soLuong * giaNhap;
                ct.hanSuDung = sp->layLoai() == LoaiSanPham::HAN_SU_DUNG
                    ? nhapChuoi("Han su dung (YYYY-MM-DD): ") : "";
                phieu.themChiTiet(ct);
            }
            std::cout << (csdl->themPhieuNhap(phieu) ? "Da tao phieu nhap cho duyet!\n" : "Khong the tao phieu nhap!\n");
        } else if (luaChon == 3) {
            std::string ma = nhapChuoi("Ma phieu nhap: ");
            std::cout << (csdl->duyetPhieuNhap(ma) ? "Da duyet phieu nhap!\n" : "Khong the duyet phieu nhap!\n");
        } else if (luaChon == 4) {
            for (const auto& gd : csdl->layDanhSachGiaoDichKho()) {
                std::cout << gd.thoiGian << " | " << gd.loai << " | " << gd.tenSP
                          << " | " << gd.soLuong << " | " << gd.lyDo << "\n";
            }
        } else if (luaChon == 5) {
            for (const auto& cb : csdl->layDanhSachCanhBao())
                std::cout << cb.loaiCanhBao << " | " << cb.tenSP << " | " << cb.noiDung << "\n";
        }
        nhanEnterDeTiepTuc();
    }
}

static void quanLyBanHang(const std::shared_ptr<CoSoDuLieu>& csdl,
                          const std::shared_ptr<NguoiDung>& nguoiDung) {
    QuanLyBanHang banHang(csdl);
    while (true) {
        int luaChon = chonMenu("QUẢN LÝ BÁN HÀNG", {
            {1, "Xem hóa đơn"}, {2, "Xác nhận đơn"},
            {3, "Giao hàng"}, {4, "Xác nhận thanh toán"},
            {5, "Hủy đơn"}, {0, "Quay lại"}
        });
        if (luaChon == 0) break;
        std::string ma;
        std::string thongBao;
        bool thanhCong = false;
        if (luaChon == 1) xemHoaDon(csdl, nguoiDung);
        else if (luaChon >= 2 && luaChon <= 5) {
            ma = nhapChuoi("Ma hoa don: ");
            if (luaChon == 2) thanhCong = banHang.xacNhanDonHang(ma, nguoiDung->layHoTen(), thongBao);
            else if (luaChon == 3) thanhCong = banHang.capNhatGiaoHang(ma, "DANG_GIAO", thongBao);
            else if (luaChon == 4) thanhCong = banHang.xacNhanThanhToan(ma, thongBao);
            else thanhCong = banHang.huyDonHang(ma, thongBao);
            std::cout << (thanhCong ? "Thao tac thanh cong!\n" : "That bai: " + thongBao + "\n");
        }
        nhanEnterDeTiepTuc();
    }
}

int main() {
    system("chcp 65001 > nul");
    khoiTaoTerminal();
    std::shared_ptr<CoSoDuLieu> csdl = CoSoDuLieu::layInstance("database/wms.json");
    csdl->khoiTao();
    AuthService auth(csdl);

    while (true) {
        int luaChon = chonMenu("ĐĂNG NHẬP HỆ THỐNG", {
            {1, "Đăng nhập"}, {2, "Đăng ký tài khoản"},
            {3, "Xác thực OTP"}, {4, "Quên mật khẩu"},
            {5, "Đặt lại mật khẩu"}, {0, "Thoát"}
        });
        if (luaChon == 0) break;
        if (luaChon == 2) {
            dangKyTaiKhoan(auth);
            nhanEnterDeTiepTuc();
            continue;
        }
        if (luaChon == 3) {
            xacThucOTP(auth);
            nhanEnterDeTiepTuc();
            continue;
        }
        if (luaChon == 4) {
            quenMatKhau(auth);
            nhanEnterDeTiepTuc();
            continue;
        }
        if (luaChon == 5) {
            datLaiMatKhau(auth);
            nhanEnterDeTiepTuc();
            continue;
        }
        if (luaChon != 1) continue;

        std::string user = nhapChuoi("Ten dang nhap: ");
        std::string pass = nhapChuoi("Mat khau: ");
        KetQuaXacThuc kq = auth.dangNhap(user, pass);
        if (!kq.thanhCong) {
            std::cout << "Dang nhap that bai: " << kq.thongBao << "\n";
            nhanEnterDeTiepTuc();
            continue;
        }

        auto nguoiDung = kq.nguoiDung;
        bool dangNhap = true;
        while (dangNhap) {
            std::vector<std::pair<int, std::string>> cacLuaChon;
            if (nguoiDung->coQuyenQuanTri()) {
                cacLuaChon = {
                    {1, "Quản lý người dùng"}, {2, "Quản lý kho"},
                    {3, "Quản lý bán hàng"}, {4, "Xem sản phẩm"},
                    {5, "Xem hóa đơn"}, {0, "Đăng xuất"}
                };
            } else if (nguoiDung->coQuyenKho()) {
                cacLuaChon = {
                    {1, "Quản lý kho"}, {2, "Xem sản phẩm"},
                    {3, "Xem hóa đơn"}, {0, "Đăng xuất"}
                };
            } else if (nguoiDung->coQuyenBanHang()) {
                cacLuaChon = {
                    {1, "Quản lý bán hàng"}, {2, "Xem sản phẩm"},
                    {0, "Đăng xuất"}
                };
            } else if (nguoiDung->coQuyenMuaHang()) {
                cacLuaChon = {
                    {1, "Xem sản phẩm"}, {2, "Đặt hàng"},
                    {3, "Xem hóa đơn của tôi"}, {0, "Đăng xuất"}
                };
            }
            std::string tieuDe = "MENU CHÍNH | " + nguoiDung->layHoTen() +
                " - " + nguoiDung->layTenVaiTro();
            int lenh = chonMenu(tieuDe, cacLuaChon);
            if (lenh == 0) {
                dangNhap = false;
            } else if (nguoiDung->coQuyenQuanTri()) {
                if (lenh == 1) quanLyNguoiDung(csdl);
                else if (lenh == 2) quanLyKho(csdl, nguoiDung);
                else if (lenh == 3) quanLyBanHang(csdl, nguoiDung);
                else if (lenh == 4) xemSanPham(csdl);
                else if (lenh == 5) xemHoaDon(csdl, nguoiDung);
            } else if (nguoiDung->coQuyenKho()) {
                if (lenh == 1) quanLyKho(csdl, nguoiDung);
                else if (lenh == 2) xemSanPham(csdl);
                else if (lenh == 3) xemHoaDon(csdl, nguoiDung);
            } else if (nguoiDung->coQuyenBanHang()) {
                if (lenh == 1) quanLyBanHang(csdl, nguoiDung);
                else if (lenh == 2) xemSanPham(csdl);
            } else if (nguoiDung->coQuyenMuaHang()) {
                if (lenh == 1) xemSanPham(csdl);
                else if (lenh == 2) datHang(csdl, nguoiDung);
                else if (lenh == 3) xemHoaDon(csdl, nguoiDung);
            }
            if (dangNhap) nhanEnterDeTiepTuc();
        }
    }

    std::cout << "Tam biet!\n";
    return 0;
}

