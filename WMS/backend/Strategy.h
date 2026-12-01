#ifndef STRATEGY_H
#define STRATEGY_H

#include <string>
#include <memory>
#include <algorithm>

// ========================================================
// MẪU THIẾT KẾ STRATEGY (CHIẾN LƯỢC)
// 1. Chiến lược tính khuyến mãi/giảm giá (Discount Strategy).
// 2. Chiến lược tính thuế giá trị gia tăng (Tax Strategy).
// ========================================================

// --------------------------------------------------------
// 1. STRATEGY: KHUYẾN MÃI/GIẢM GIÁ
// --------------------------------------------------------
class IChienLuocGiamGia {
public:
    virtual ~IChienLuocGiamGia() {}
    virtual std::string layMaChienLuoc() const = 0;
    virtual std::string layTenChienLuoc() const = 0;
    virtual double tinhSoTienGiam(double tongTienGoc) const = 0;
};

// Không áp dụng giảm giá.
class KhongGiamGia : public IChienLuocGiamGia {
public:
    std::string layMaChienLuoc() const override { return "KHONG_GIAM"; }
    std::string layTenChienLuoc() const override { return "Không giảm giá"; }
    double tinhSoTienGiam(double /*tongTienGoc*/) const override {
        return 0.0;
    }
};

// Giảm giá theo phần trăm (%).
class GiamGiaPhanTram : public IChienLuocGiamGia {
private:
    double phanTram; // Ví dụ: 10.0 tương ứng 10%.
    double giamToiDa;
public:
    GiamGiaPhanTram(double pt = 10.0, double maxGiam = 500000.0) 
        : phanTram(pt), giamToiDa(maxGiam) {}

    std::string layMaChienLuoc() const override { return "GIAM_PHAN_TRAM"; }
    std::string layTenChienLuoc() const override { 
        return "Giảm " + std::to_string((int)phanTram) + "% tổng đơn hàng";
    }
    double tinhSoTienGiam(double tongTienGoc) const override {
        double tienGiam = tongTienGoc * (phanTram / 100.0);
        return std::min(tienGiam, giamToiDa);
    }
};

// Giảm giá theo số tiền cố định khi đơn hàng đạt ngưỡng tối thiểu.
class GiamGiaSoTienCoDinh : public IChienLuocGiamGia {
private:
    double soTienGiam;
    double donToiThieu;
public:
    GiamGiaSoTienCoDinh(double tienGiam = 30000.0, double minDon = 200000.0)
        : soTienGiam(tienGiam), donToiThieu(minDon) {}

    std::string layMaChienLuoc() const override { return "GIAM_SO_TIEN"; }
    std::string layTenChienLuoc() const override { 
        return "Giảm cố định 30.000 đồng cho đơn từ 200.000 đồng";
    }
    double tinhSoTienGiam(double tongTienGoc) const override {
        if (tongTienGoc >= donToiThieu) {
            return soTienGiam;
        }
        return 0.0;
    }
};

// Giảm giá dành cho khách hàng thân thiết/VIP (15%).
class GiamGiaKhachHangVIP : public IChienLuocGiamGia {
public:
    std::string layMaChienLuoc() const override { return "GIAM_VIP"; }
    std::string layTenChienLuoc() const override { return "Tri ân khách hàng VIP (giảm 15%)"; }
    double tinhSoTienGiam(double tongTienGoc) const override {
        return tongTienGoc * 0.15;
    }
};

// --------------------------------------------------------
// 2. STRATEGY: TÍNH THUẾ (TAX STRATEGY)
// --------------------------------------------------------
class IChienLuocThue {
public:
    virtual ~IChienLuocThue() {}
    virtual std::string layMaThue() const = 0;
    virtual std::string layTenThue() const = 0;
    virtual double tinhThue(double tongTienSauGiam) const = 0;
};

// Thuế VAT 10% mặc định.
class ThueVAT10 : public IChienLuocThue {
public:
    std::string layMaThue() const override { return "VAT_10"; }
    std::string layTenThue() const override { return "Thuế VAT (10%)"; }
    double tinhThue(double tongTienSauGiam) const override {
        return tongTienSauGiam * 0.10;
    }
};

// Thuế VAT 5% (hàng hóa ưu đãi).
class ThueVAT5 : public IChienLuocThue {
public:
    std::string layMaThue() const override { return "VAT_5"; }
    std::string layTenThue() const override { return "Thuế VAT ưu đãi (5%)"; }
    double tinhThue(double tongTienSauGiam) const override {
        return tongTienSauGiam * 0.05;
    }
};

// Miễn thuế (0%) - hàng nông sản, thiết yếu.
class ThueMienGiam : public IChienLuocThue {
public:
    std::string layMaThue() const override { return "MIEN_THUE"; }
    std::string layTenThue() const override { return "Miễn thuế (0%)"; }
    double tinhThue(double /*tongTienSauGiam*/) const override {
        return 0.0;
    }
};

// Factory hỗ trợ tạo chiến lược linh hoạt.
class BoChonChienLuoc {
public:
    static std::shared_ptr<IChienLuocGiamGia> taoChienLuocGiamGia(const std::string& loai) {
        if (loai == "GIAM_PHAN_TRAM") return std::make_shared<GiamGiaPhanTram>(10.0);
        if (loai == "GIAM_SO_TIEN") return std::make_shared<GiamGiaSoTienCoDinh>(30000.0, 200000.0);
        if (loai == "GIAM_VIP") return std::make_shared<GiamGiaKhachHangVIP>();
        return std::make_shared<KhongGiamGia>();
    }

    static std::shared_ptr<IChienLuocThue> taoChienLuocThue(const std::string& loai) {
        if (loai == "VAT_5") return std::make_shared<ThueVAT5>();
        if (loai == "MIEN_THUE") return std::make_shared<ThueMienGiam>();
        return std::make_shared<ThueVAT10>();
    }
};

#endif // STRATEGY_H

