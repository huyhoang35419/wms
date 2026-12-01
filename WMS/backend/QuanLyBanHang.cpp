#include "QuanLyBanHang.h"
#include "Command.cpp" // Để sử dụng LenhHuyHoaDon.
#include <chrono>
#include <ctime>
#include <iomanip>

static std::string layNgayGioHienTai() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&t);
    std::ostringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

bool QuanLyBanHang::taoDonHangMoi(const std::string& maKH, const std::string& tenKH, const std::string& sdt,
                                  const std::string& diaChi, const std::vector<MonHangDatMua>& danhSachMon,
                                  const std::string& loaiThue,
                                  const std::string& phuongThucTT, const std::string& ghiChu,
                                  std::string& maHDMoi, std::string& thongBaoLoi) {
    if (danhSachMon.empty()) {
        thongBaoLoi = "Giỏ hàng đang trống, không thể đặt hàng!";
        return false;
    }

    if (tenKH.empty() || sdt.empty()) {
        thongBaoLoi = "Vui lòng nhập đầy đủ tên người nhận và số điện thoại!";
        return false;
    }

    auto kh = std::dynamic_pointer_cast<KhachHang>(csdl->timNguoiDungTheoMa(maKH));
    const std::string loaiGiamGia = kh && kh->layDiemTichLuy() >= 1000.0
        ? "GIAM_VIP"
        : "KHONG_GIAM";

    // Thuế miễn giảm cần được xác định theo từng mặt hàng, không nhận lựa chọn từ yêu cầu.
    if (loaiThue == "MIEN_THUE" || loaiThue == "VAT_5") {
        thongBaoLoi = "Không thể tự chọn mức thuế; thuế phải được xác định từ danh mục hàng hóa.";
        return false;
    }
    if (loaiThue != "" && loaiThue != "VAT_10") {
        thongBaoLoi = "Loại thuế không hợp lệ.";
        return false;
    }

    maHDMoi = csdl->sinhMaHoaDon();
    auto hd = std::make_shared<HoaDon>(
        maHDMoi, layNgayGioHienTai(), maKH, tenKH, sdt, diaChi, phuongThucTT,
        "CHO_XAC_NHAN", (phuongThucTT == "CHUYEN_KHOAN" ? "CHUA_THANH_TOAN" : "CHUA_THANH_TOAN"),
        "Online-Web", ghiChu);

    int demCT = 1;
    for (const auto& mon : danhSachMon) {
        if (mon.soLuong <= 0) {
            thongBaoLoi = "Số lượng mỗi sản phẩm phải lớn hơn 0!";
            return false;
        }
        auto sp = csdl->timSanPhamTheoMa(mon.maSP);
        if (!sp) {
            thongBaoLoi = "Không tìm thấy sản phẩm có mã " + mon.maSP;
            return false;
        }

        std::string loiKho;
        if (!sp->kiemTraXuatKho(mon.soLuong, loiKho)) {
            thongBaoLoi = "Sản phẩm " + sp->layTenSP() + ": " + loiKho;
            return false;
        }

        // Tính đơn giá tại thời điểm bán.
        double donGia = sp->tinhGiaBanThucTe(1.0);
        std::string maCT = "CT" + std::to_string(demCT++) + "_" + maHDMoi;
        ChiTietHoaDon ct(maCT, maHDMoi, sp->layMaSP(), sp->layTenSP(), mon.soLuong, donGia);
        *hd += ct;
    }

    // Áp dụng Strategy giảm giá và thuế.
    auto clGiamGia = BoChonChienLuoc::taoChienLuocGiamGia(loaiGiamGia);
    auto clThue = BoChonChienLuoc::taoChienLuocThue(loaiThue);
    hd->apDungChienLuoc(clGiamGia, clThue);

    if (!csdl->themHoaDon(hd)) {
        thongBaoLoi = "Lỗi tồn kho hoặc không thể lưu hóa đơn!";
        return false;
    }

    return true;
}

bool QuanLyBanHang::xacNhanDonHang(const std::string& maHD, const std::string& nguoiXuLy, std::string& thongBaoLoi) {
    auto hd = csdl->timHoaDonTheoMa(maHD);
    if (!hd) {
        thongBaoLoi = "Không tìm thấy đơn hàng " + maHD;
        return false;
    }
    if (hd->layTrangThaiDon() != "CHO_XAC_NHAN") {
        thongBaoLoi = "Đơn hàng đang ở trạng thái: " + hd->layTrangThaiDon();
        return false;
    }

    return csdl->capNhatTrangThaiHoaDon(maHD, "DA_XAC_NHAN", "", nguoiXuLy);
}

bool QuanLyBanHang::capNhatGiaoHang(const std::string& maHD, const std::string& trangThaiMoi, std::string& thongBaoLoi) {
    auto hd = csdl->timHoaDonTheoMa(maHD);
    if (!hd) {
        thongBaoLoi = "Không tìm thấy đơn hàng " + maHD;
        return false;
    }

    std::string ttThanhToan = "";
    if (hd->layTrangThaiDon() == "DA_XAC_NHAN" && trangThaiMoi != "DANG_GIAO") {
        thongBaoLoi = "Đơn đã xác nhận chỉ có thể chuyển sang trạng thái đang giao.";
        return false;
    }
    if (hd->layTrangThaiDon() == "DANG_GIAO" && trangThaiMoi != "DA_GIAO") {
        thongBaoLoi = "Đơn đang giao chỉ có thể chuyển sang trạng thái đã giao.";
        return false;
    }
    if (trangThaiMoi == "DA_GIAO") {
        // Thanh toán khi nhận hàng được thu lúc giao; chuyển khoản phải được ghi nhận riêng.
        if (hd->layPhuongThucThanhToan() == "TIEN_MAT")
        ttThanhToan = "DA_THANH_TOAN";
    } else if (trangThaiMoi != "DANG_GIAO") {
        thongBaoLoi = "Trạng thái giao hàng không hợp lệ.";
        return false;
    }

    return csdl->capNhatTrangThaiHoaDon(maHD, trangThaiMoi, ttThanhToan, "");
}

bool QuanLyBanHang::xacNhanThanhToan(const std::string& maHD, std::string& thongBaoLoi) {
    auto hd = csdl->timHoaDonTheoMa(maHD);
    if (!hd) {
        thongBaoLoi = "Không tìm thấy đơn hàng " + maHD;
        return false;
    }
    if (hd->layPhuongThucThanhToan() != "CHUYEN_KHOAN" || hd->layTrangThaiDon() != "DA_GIAO") {
        thongBaoLoi = "Chỉ ghi nhận thanh toán chuyển khoản cho đơn đã giao.";
        return false;
    }
    if (hd->layTrangThaiDon() == "DA_HUY" || hd->layTrangThaiDon() == "DA_TRA_HANG" ||
        hd->layTrangThaiThanhToan() == "DA_THANH_TOAN" || hd->layTrangThaiThanhToan() == "DA_HOAN_TIEN") {
        thongBaoLoi = "Đơn không ở trạng thái có thể ghi nhận thanh toán.";
        return false;
    }
    return csdl->capNhatTrangThaiHoaDon(maHD, "", "DA_THANH_TOAN", "");
}

bool QuanLyBanHang::huyDonHang(const std::string& maHD, std::string& thongBaoLoi) {
    auto lenhHuy = std::make_shared<LenhHuyHoaDon>(maHD, csdl);
    return quanLyLenh.thucThiLenh(lenhHuy, thongBaoLoi);
}

bool QuanLyBanHang::hoanTacHuyDon(std::string& thongBaoLoi) {
    return quanLyLenh.hoanTacLenhGanNhat(thongBaoLoi);
}
