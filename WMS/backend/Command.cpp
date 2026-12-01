#ifndef COMMAND_IMPL_H
#define COMMAND_IMPL_H

#include "Command.h"
#include "CoSoDuLieu.h"

// Lệnh hủy đơn hàng (Command Pattern).
class LenhHuyHoaDon : public ILenh {
private:
    std::string maHoaDon;
    std::string trangThaiCu;
    std::string trangThaiThanhToanCu;
    bool daTungHoanKho;
    std::shared_ptr<CoSoDuLieu> csdl;

public:
    LenhHuyHoaDon(const std::string& maHD, std::shared_ptr<CoSoDuLieu> db)
        : maHoaDon(maHD), daTungHoanKho(false), csdl(db) {}

    std::string layTenLenh() const override { return "HuyHoaDon"; }
    std::string layMaDoiTuong() const override { return maHoaDon; }

    bool thucHien(std::string& thongBaoLoi) override {
        auto hd = csdl->timHoaDonTheoMa(maHoaDon);
        if (!hd) {
            thongBaoLoi = "Không tìm thấy hóa đơn " + maHoaDon;
            return false;
        }

        if (!hd->coTheHuy()) {
            thongBaoLoi = "Đơn hàng đã hoàn tất hoặc đã bị hủy trước đó!";
            return false;
        }

        trangThaiCu = hd->layTrangThaiDon();
        trangThaiThanhToanCu = hd->layTrangThaiThanhToan();

        // Kiểm tra đơn hàng đã xuất kho hay chưa để hoàn tồn kho an toàn.
        // Nếu đơn chưa hoàn kho thì mới hoàn kho khi hủy.
        bool thanhCong = csdl->capNhatTrangThaiHoaDon(maHoaDon, "DA_HUY", 
                               (trangThaiThanhToanCu == "DA_THANH_TOAN" ? "DA_HOAN_TIEN" : "CHUA_THANH_TOAN"),
                               "System-Command");
        if (thanhCong) {
            daTungHoanKho = true;
            return true;
        }
        thongBaoLoi = "Không thể cập nhật trạng thái hóa đơn!";
        return false;
    }

    bool hoanTac(std::string& thongBaoLoi) override {
        auto hd = csdl->timHoaDonTheoMa(maHoaDon);
        if (!hd) {
            thongBaoLoi = "Không tìm thấy hóa đơn để hoàn tác!";
            return false;
        }
        if (!daTungHoanKho) {
            thongBaoLoi = "Không có thay đổi tồn kho để hoàn tác.";
            return false;
        }
        if (!csdl->hoanTacHuyHoaDon(maHoaDon, trangThaiCu, trangThaiThanhToanCu)) {
            thongBaoLoi = csdl->layLoiLuuGanNhat();
            if (thongBaoLoi.empty()) thongBaoLoi = "Không thể hoàn tác đơn hàng; tồn kho không đủ hoặc ghi dữ liệu thất bại.";
            return false;
        }
        return true;
    }
};

#endif // COMMAND_IMPL_H

