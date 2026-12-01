#ifndef SANPHAM_H
#define SANPHAM_H

#include <string>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <vector>
#include <algorithm>
#include <ctime>
#include <chrono>
#include <cmath>

inline bool ngayISOHopLe(const std::string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (size_t i = 0; i < s.size(); ++i) if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9')) return false;
    try {
        int y = std::stoi(s.substr(0,4)), m = std::stoi(s.substr(5,2)), d = std::stoi(s.substr(8,2));
        return std::chrono::year_month_day{std::chrono::year{y}, std::chrono::month{static_cast<unsigned>(m)}, std::chrono::day{static_cast<unsigned>(d)}}.ok();
    } catch (...) { return false; }
}
inline std::string ngayHienTaiISO() {
    std::time_t now = std::time(nullptr); std::tm tmNow = *std::localtime(&now);
    char buf[11]; std::strftime(buf, sizeof(buf), "%Y-%m-%d", &tmNow); return buf;
}

// ========================================================
// TÍNH KẾ THỪA VÀ ĐA HÌNH TRONG OOP (INHERITANCE & POLYMORPHISM)
// ========================================================

enum class LoaiSanPham {
    THUONG,         // Sản phẩm thông thường (đồ gia dụng, văn phòng phẩm...).
    HAN_SU_DUNG,    // Sản phẩm có hạn sử dụng (sữa, bánh mì, thực phẩm...).
    THEO_CAN        // Sản phẩm bán theo khối lượng (thịt, gạo, rau củ).
};

// Lớp cơ sở trừu tượng (Abstract Base Class).
class SanPham {
protected:
    std::string maSP;
    std::string tenSP;
    std::string donViTinh;
    double giaNhap;
    double giaVonBinhQuan;
    double giaBan;
    double soLuongTon;
    double tonToiThieu;
    double tonToiDa;
    std::string viTriKho;
    std::string moTa;
    std::string hinhAnh;

public:
    SanPham(const std::string& ma, const std::string& ten, const std::string& dvt,
            double gNhap, double gBan, double slTon, double minTon, double maxTon,
            const std::string& viTri, const std::string& mTa = "", const std::string& img = "")
        : maSP(ma), tenSP(ten), donViTinh(dvt), giaNhap(gNhap), giaVonBinhQuan(gNhap), giaBan(gBan),
          soLuongTon(slTon), tonToiThieu(minTon), tonToiDa(maxTon),
          viTriKho(viTri), moTa(mTa), hinhAnh(img) {}

    virtual ~SanPham() {}

    // Hàm truy xuất và cập nhật (Getter & Setter).
    std::string layMaSP() const { return maSP; }
    std::string layTenSP() const { return tenSP; }
    std::string layDonViTinh() const { return donViTinh; }
    double layGiaNhap() const { return giaNhap; }
    double layGiaVonBinhQuan() const { return giaVonBinhQuan; }
    void nhapThemGiaVon(double soLuongNhap, double donGia) {
        const double tonCu = soLuongTon;
        if (tonCu + soLuongNhap > 0) giaVonBinhQuan = (tonCu * giaVonBinhQuan + soLuongNhap * donGia) / (tonCu + soLuongNhap);
    }
    void datGiaVonBinhQuan(double gia) { if (gia >= 0) giaVonBinhQuan = gia; }
    double layGiaBan() const { return giaBan; }
    double laySoLuongTon() const { return soLuongTon; }
    double layTonToiThieu() const { return tonToiThieu; }
    double layTonToiDa() const { return tonToiDa; }
    std::string layViTriKho() const { return viTriKho; }
    std::string layMoTa() const { return moTa; }
    std::string layHinhAnh() const { return hinhAnh; }

    virtual void capNhatSoLuongTon(double delta) {
        soLuongTon += delta;
        if (soLuongTon < 0) soLuongTon = 0;
    }

    virtual void datSoLuongTon(double sl) {
        soLuongTon = (sl >= 0) ? sl : 0;
    }

    void capNhatThongTin(const std::string& ten, const std::string& dvt, double gNhap,
                         double gBan, double minTon, double maxTon, const std::string& viTri, const std::string& mTa) {
        tenSP = ten;
        donViTinh = dvt;
        giaNhap = gNhap;
        giaBan = gBan;
        tonToiThieu = minTon;
        tonToiDa = maxTon;
        viTriKho = viTri;
        moTa = mTa;
    }

    // Phương thức kiểm tra tồn kho.
    bool sapHetHang() const {
        return soLuongTon <= tonToiThieu;
    }

    // Các phương thức thuần ảo (Pure Virtual Functions) - thể hiện tính đa hình.
    virtual LoaiSanPham layLoai() const = 0;
    virtual std::string layTenLoai() const = 0;
    virtual double tinhGiaBanThucTe(double soLuong = 1.0) const = 0;
    virtual double tinhLuongTonTieuHao(double soLuongBan) const { return soLuongBan; }
    virtual bool kiemTraXuatKho(double soLuongCanXuat, std::string& lyDoLoi) const = 0;
    virtual std::string xuatThongTinJSON() const = 0;
};

// 1. Sản phẩm thông thường.
class SanPhamThuong : public SanPham {
public:
    SanPhamThuong(const std::string& ma, const std::string& ten, const std::string& dvt,
                  double gNhap, double gBan, double slTon, double minTon = 5, double maxTon = 200,
                  const std::string& viTri = "Khu A", const std::string& mTa = "", const std::string& img = "")
        : SanPham(ma, ten, dvt, gNhap, gBan, slTon, minTon, maxTon, viTri, mTa, img) {}

    LoaiSanPham layLoai() const override { return LoaiSanPham::THUONG; }
    std::string layTenLoai() const override { return "THUONG"; }

    double tinhGiaBanThucTe(double soLuong = 1.0) const override {
        return giaBan * soLuong;
    }

    bool kiemTraXuatKho(double soLuongCanXuat, std::string& lyDoLoi) const override {
        if (soLuongCanXuat <= 0) {
            lyDoLoi = "Số lượng xuất phải lớn hơn 0!";
            return false;
        }
        if (soLuongCanXuat > soLuongTon) {
            lyDoLoi = "Không đủ tồn kho! Hiện còn: " + std::to_string((int)soLuongTon);
            return false;
        }
        return true;
    }

    std::string xuatThongTinJSON() const override;
};

// 2. Sản phẩm có hạn sử dụng (quản lý HSD, FEFO, cảnh báo cận hạn).
class SanPhamHanSuDung : public SanPham {
public:
    struct LoHang { double soLuong; std::string ngaySanXuat; std::string hanSuDung; };
private:
    std::vector<LoHang> cacLoHang;
    std::string ngaySanXuat; // YYYY-MM-DD
    std::string hanSuDung;   // YYYY-MM-DD

public:
    SanPhamHanSuDung(const std::string& ma, const std::string& ten, const std::string& dvt,
                     double gNhap, double gBan, double slTon,
                     const std::string& nsx, const std::string& hsd,
                     double minTon = 10, double maxTon = 300,
                     const std::string& viTri = "Khu B (mát/lạnh)", const std::string& mTa = "", const std::string& img = "")
        : SanPham(ma, ten, dvt, gNhap, gBan, slTon, minTon, maxTon, viTri, mTa, img),
          ngaySanXuat(nsx), hanSuDung(hsd) {
        if (slTon > 0 && ngayISOHopLe(hsd)) cacLoHang.push_back({slTon, nsx, hsd});
    }

    LoaiSanPham layLoai() const override { return LoaiSanPham::HAN_SU_DUNG; }
    std::string layTenLoai() const override { return "HAN_SU_DUNG"; }

    std::string layNgaySanXuat() const { return ngaySanXuat; }
    std::string layHanSuDung() const { return hanSuDung; }
    std::string layHanLoFEFO() const {
        std::string minDate;
        for (const auto& lo : cacLoHang) if (lo.soLuong > 1e-9 && ngayISOHopLe(lo.hanSuDung) && (minDate.empty() || lo.hanSuDung < minDate)) minDate = lo.hanSuDung;
        return minDate;
    }
    void capNhatHSD(const std::string& nsx, const std::string& hsd) {
        ngaySanXuat = nsx;
        hanSuDung = hsd;
    }
    const std::vector<LoHang>& layCacLoHang() const { return cacLoHang; }
    void datCacLoHang(const std::vector<LoHang>& lots) {
        cacLoHang = lots;
        std::sort(cacLoHang.begin(), cacLoHang.end(), [](const LoHang& a, const LoHang& b) { return a.hanSuDung < b.hanSuDung; });
        if (!cacLoHang.empty()) { ngaySanXuat = cacLoHang.front().ngaySanXuat; hanSuDung = cacLoHang.front().hanSuDung; }
    }
    void nhapLo(double soLuong, const std::string& nsx, const std::string& hsd) {
        if (soLuong <= 0 || !ngayISOHopLe(hsd)) return;
        cacLoHang.push_back({soLuong, nsx, hsd});
        std::sort(cacLoHang.begin(), cacLoHang.end(), [](const LoHang& a, const LoHang& b) { return a.hanSuDung < b.hanSuDung; });
        ngaySanXuat = cacLoHang.front().ngaySanXuat; hanSuDung = cacLoHang.front().hanSuDung;
        SanPham::capNhatSoLuongTon(soLuong);
    }
    void capNhatSoLuongTon(double delta) override {
        if (delta > 0) {
            if (ngayISOHopLe(hanSuDung)) cacLoHang.push_back({delta, ngaySanXuat, hanSuDung});
            std::sort(cacLoHang.begin(), cacLoHang.end(), [](const LoHang& a, const LoHang& b) { return a.hanSuDung < b.hanSuDung; });
            SanPham::capNhatSoLuongTon(delta); return;
        }
        double canXuat = -delta;
        const std::string today = ngayHienTaiISO();
        for (auto& lo : cacLoHang) { if (lo.hanSuDung < today) continue; double lay = std::min(canXuat, lo.soLuong); lo.soLuong -= lay; canXuat -= lay; if (canXuat <= 1e-9) break; }
        cacLoHang.erase(std::remove_if(cacLoHang.begin(), cacLoHang.end(), [](const LoHang& lo) { return lo.soLuong <= 1e-9; }), cacLoHang.end());
        SanPham::capNhatSoLuongTon(delta);
        if (!cacLoHang.empty()) { ngaySanXuat = cacLoHang.front().ngaySanXuat; hanSuDung = cacLoHang.front().hanSuDung; }
    }
    void datSoLuongTon(double sl) override {
        if (sl < 0) return;
        if (std::abs(sl - soLuongTon) <= 1e-9) return;

        if (sl > soLuongTon) {
            const double delta = sl - soLuongTon;
            if (ngayISOHopLe(hanSuDung)) {
                cacLoHang.push_back({delta, ngaySanXuat, hanSuDung});
                std::sort(cacLoHang.begin(), cacLoHang.end(), [](const LoHang& a, const LoHang& b) { return a.hanSuDung < b.hanSuDung; });
            }
            soLuongTon = sl;
            if (!cacLoHang.empty()) { ngaySanXuat = cacLoHang.front().ngaySanXuat; hanSuDung = cacLoHang.front().hanSuDung; }
            return;
        }

        double canGiam = soLuongTon - sl;
        for (auto& lo : cacLoHang) {
            if (lo.hanSuDung < ngayHienTaiISO()) continue;
            const double lay = std::min(canGiam, lo.soLuong);
            lo.soLuong -= lay;
            canGiam -= lay;
            if (canGiam <= 1e-9) break;
        }
        cacLoHang.erase(std::remove_if(cacLoHang.begin(), cacLoHang.end(), [](const LoHang& lo) { return lo.soLuong <= 1e-9; }), cacLoHang.end());
        soLuongTon = sl;
        if (!cacLoHang.empty()) { ngaySanXuat = cacLoHang.front().ngaySanXuat; hanSuDung = cacLoHang.front().hanSuDung; }
    }

    // Tính số ngày còn lại đến hạn sử dụng.
    int tinhSoNgayConLai() const;
    bool daHetHan() const;
    bool sapHetHan(int nguongNgay = 7) const;

    double tinhGiaBanThucTe(double soLuong = 1.0) const override {
        // Nếu sắp hết hạn trong vòng 3 ngày, giảm giá 30% để xả kho theo FEFO.
        if (sapHetHan(3) && !daHetHan()) {
            return giaBan * 0.7 * soLuong;
        }
        return giaBan * soLuong;
    }

    bool kiemTraXuatKho(double soLuongCanXuat, std::string& lyDoLoi) const override {
        if (soLuongCanXuat <= 0) {
            lyDoLoi = "Số lượng xuất phải lớn hơn 0!";
            return false;
        }
        double tonConHan = 0;
        const std::string today = ngayHienTaiISO();
        for (const auto& lo : cacLoHang) if (ngayISOHopLe(lo.hanSuDung) && lo.hanSuDung >= today) tonConHan += lo.soLuong;
        if (soLuongCanXuat > tonConHan) {
            lyDoLoi = "Sản phẩm đã hết hạn sử dụng (" + hanSuDung + "), không được xuất bán!";
            return false;
        }
        if (soLuongCanXuat > soLuongTon) {
            lyDoLoi = "Tồn kho không đủ để xuất!";
            return false;
        }
        return true;
    }

    std::string xuatThongTinJSON() const override;
};

// 3. Sản phẩm bán theo cân (khối lượng, tỷ lệ hao hụt).
class SanPhamTheoCan : public SanPham {
private:
    double trongLuongMacDinh; // Ví dụ: túi 5 kg hoặc 1 kg.
    double heSoHaoHut;        // Tỷ lệ hao hụt tự nhiên (ví dụ: 0.01 = 1%).

public:
    SanPhamTheoCan(const std::string& ma, const std::string& ten, const std::string& dvt,
                   double gNhap, double gBan, double slTon,
                   double trongLuong = 1.0, double haoHut = 0.01,
                   double minTon = 20, double maxTon = 500,
                   const std::string& viTri = "Khu C (kho cân)", const std::string& mTa = "", const std::string& img = "")
        : SanPham(ma, ten, dvt, gNhap, gBan, slTon, minTon, maxTon, viTri, mTa, img),
          trongLuongMacDinh(trongLuong), heSoHaoHut(haoHut) {}

    LoaiSanPham layLoai() const override { return LoaiSanPham::THEO_CAN; }
    std::string layTenLoai() const override { return "THEO_CAN"; }

    double layTrongLuongMacDinh() const { return trongLuongMacDinh; }
    double layHeSoHaoHut() const { return heSoHaoHut; }

    double tinhGiaBanThucTe(double soLuongKg = 1.0) const override {
        // Tính theo khối lượng thực tế.
        return giaBan * soLuongKg;
    }

    double tinhLuongTonTieuHao(double soLuongBan) const override {
        return soLuongBan * (1.0 + heSoHaoHut);
    }

    bool kiemTraXuatKho(double soLuongCanXuat, std::string& lyDoLoi) const override {
        if (soLuongCanXuat <= 0.0) {
            lyDoLoi = "Khối lượng xuất phải lớn hơn 0!";
            return false;
        }
        // Tính cả tỷ lệ hao hụt khi xuất.
        double tongCanXuat = tinhLuongTonTieuHao(soLuongCanXuat);
        if (tongCanXuat > soLuongTon) {
            lyDoLoi = "Khối lượng trong kho không đủ (đã tính cả hao hụt)!";
            return false;
        }
        return true;
    }

    std::string xuatThongTinJSON() const override;
};

#endif // SANPHAM_H

