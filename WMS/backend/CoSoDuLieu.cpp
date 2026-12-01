#include "CoSoDuLieu.h"
#include "JsonUtil.h"
#include <fstream>
#include <iostream>
#include <ctime>
#include <chrono>
#include <iomanip>
#include <algorithm>
#include <regex>
#include <filesystem>
#include <unordered_map>

std::shared_ptr<CoSoDuLieu> CoSoDuLieu::instance = nullptr;
std::mutex CoSoDuLieu::mutexKhoa;

static std::string jsonString(const std::string& obj, const std::string& key, const std::string& def = "") {
    std::regex re("\\\"" + key + "\\\"\\s*:\\s*\\\"((?:\\\\.|[^\\\"\\\\])*)\\\"");
    std::smatch m;
    if (!std::regex_search(obj, m, re)) return def;
    std::string s = m[1].str(), out;
    for (size_t i=0; i<s.size(); ++i) {
        if (s[i]=='\\' && i+1<s.size()) { char c=s[++i]; out += c=='n'?'\n':(c=='r'?'\r':(c=='t'?'\t':c)); }
        else out += s[i];
    }
    return out;
}
static double jsonNumber(const std::string& obj, const std::string& key, double def = 0) {
    std::regex re("\\\"" + key + "\\\"\\s*:\\s*(-?[0-9]+(?:\\.[0-9]+)?)"); std::smatch m;
    if (!std::regex_search(obj,m,re)) return def;
    try { return std::stod(m[1].str()); } catch (...) { return def; }
}
static bool jsonBool(const std::string& obj, const std::string& key) {
    std::regex re("\\\"" + key + "\\\"\\s*:\\s*true"); return std::regex_search(obj,re);
}
static std::vector<std::string> jsonObjects(const std::string& json, const std::string& key) {
    std::vector<std::string> out; auto p=json.find("\""+key+"\""); if(p==std::string::npos)return out;
    p=json.find('[',p); if(p==std::string::npos)return out; int depth=0; bool quoted=false,esc=false; size_t start=0;
    for(size_t i=p+1;i<json.size();++i){char c=json[i];if(quoted){if(esc)esc=false;else if(c=='\\')esc=true;else if(c=='\"')quoted=false;continue;}if(c=='\"'){quoted=true;continue;}if(c=='{'){if(depth++==0)start=i;}else if(c=='}'&&depth>0&&--depth==0)out.push_back(json.substr(start,i-start+1));else if(c==']'&&depth==0)break;}
    return out;
}

static std::vector<NhaCungCap> nhaCungCapMau() {
    return {
        {"NCC001", "Công ty TNHH Phân Phối Hà Nội", "", "", "", "DANG_HOP_TAC"},
        {"NCC002", "Công ty Cổ phần Thương mại An Phát", "", "", "", "DANG_HOP_TAC"},
        {"NCC003", "Công ty TNHH Thực phẩm Sạch Việt", "", "", "", "DANG_HOP_TAC"},
        {"NCC004", "Công ty Cổ phần Sữa Việt Nam (Vinamilk)", "02838236688", "TP. Hồ Chí Minh", "lienhe@vinamilk.com.vn", "DANG_HOP_TAC"},
        {"NCC005", "Công ty TNHH MM Mega Market Việt Nam", "", "", "", "DANG_HOP_TAC"},
        {"NCC006", "Công ty Cổ phần Bán lẻ Kỹ thuật số FPT", "", "", "", "DANG_HOP_TAC"}
    };
}

static std::string layThoiGianHienTai() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&t);
    std::ostringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

static std::string layNgayHienTai() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&t);
    std::ostringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%d");
    return ss.str();
}

CoSoDuLieu::CoSoDuLieu(const std::string& filePath)
    : duongDanFile(filePath), demCanhBao(10), demHoaDon(10), demPhieuNhap(10), demKiemKe(10), demNguoiDung(10), demGiaoDichKho(0), demNhaCungCap(0) {
    trungTamCanhBao.dangKyQuanSat(std::make_shared<QuanSatThuKho>());
    trungTamCanhBao.dangKyQuanSat(std::make_shared<QuanSatBanHang>());
}

void CoSoDuLieu::ghiNhanGiaoDichKho(const std::string& loai, const std::string& maThamChieu,
                                   const std::string& nguoiThucHien, const std::string& maSP,
                                   const std::string& tenSP, double soLuong, const std::string& lyDo) {
    std::ostringstream id;
    id << "GDK" << std::setw(5) << std::setfill('0') << ++demGiaoDichKho;
    danhSachGiaoDichKho.push_back({id.str(), layThoiGianHienTai(), loai, maThamChieu,
                                   nguoiThucHien, maSP, tenSP, lyDo, soLuong});
}

std::shared_ptr<CoSoDuLieu> CoSoDuLieu::layInstance(const std::string& filePath) {
    std::lock_guard<std::mutex> lock(mutexKhoa);
    if (!instance) {
        instance = std::shared_ptr<CoSoDuLieu>(new CoSoDuLieu(filePath));
        instance->khoiTao();
    }
    return instance;
}

void CoSoDuLieu::khoiTao() {
    std::string targetPath = duongDanFile;
    std::ifstream current(targetPath);
    if (!current.good()) {
        const std::string fallback = "../" + targetPath;
        std::ifstream parent(fallback);
        if (parent.good()) { targetPath = fallback; duongDanFile = fallback; parent.close(); }
        else { targetPath = fallback; duongDanFile = fallback; }
    }
    current.close();
    current.open(targetPath);
    if (!current.good()) {
        auto slash = targetPath.find_last_of("/\\");
        const std::string legacyPath = targetPath.substr(0, slash == std::string::npos ? 0 : slash + 1) + "wms.db";
        std::ifstream legacy(legacyPath);
        if (legacy.good()) { duongDanFile = legacyPath; legacy.close(); docTuDia(); duongDanFile = targetPath; luuXuongDia(); }
        else { napDuLieuMau(); luuXuongDia(); }
    } else {
        current.close();
        docTuDia();
    }
    kiemTraVaPhatCanhBaoTuDong();
}

void CoSoDuLieu::napDuLieuMau() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    danhSachNguoiDung.clear();
    danhSachSanPham.clear();
    danhSachHoaDon.clear();
    danhSachPhieuNhap.clear();
    danhSachKiemKe.clear();
    danhSachCanhBao.clear();
    danhSachGiaoDichKho.clear();
    danhSachNhaCungCap.clear();

    danhSachNhaCungCap = nhaCungCapMau();
    demNhaCungCap = static_cast<int>(danhSachNhaCungCap.size());

    // 1. Người dùng mẫu.
    danhSachNguoiDung.push_back(std::make_shared<QuanTriVien>(
        "ND01", "admin", "admin123", "Quản trị viên hệ thống", "admin@wms.com", "0901234567"));
    danhSachNguoiDung.push_back(std::make_shared<NguoiQuanLyKho>(
        "ND02", "thukho", "kho123", "Nguyễn Văn Kho", "thukho@wms.com", "0912345678"));
    danhSachNguoiDung.push_back(std::make_shared<NhanVienBanHang>(
        "ND03", "banhang", "banhang123", "Trần Thị Bán Hàng", "banhang@wms.com", "0923456789"));
    danhSachNguoiDung.push_back(std::make_shared<KhachHang>(
        "ND04", "khachhang", "khach123", "Lê Hoàng Khách Mua", "khachhang@gmail.com", "0934567890", 150.0));

    // 2. Sản phẩm mẫu - đa hình (Polymorphism).
    // Sản phẩm thông thường.
    danhSachSanPham.push_back(std::make_shared<SanPhamThuong>(
        "SP01", "Bình giữ nhiệt inox 800 ml Lock&Lock", "Cái", 120000, 185000, 44, 10, 200, "Khu A - Kệ 01",
        "Bình inox 304 cao cấp, giữ nhiệt nóng lạnh 24 giờ"));
    danhSachSanPham.push_back(std::make_shared<SanPhamThuong>(
        "SP02", "Bàn phím cơ chơi game E-Dra EK387", "Chiếc", 450000, 690000, 8, 10, 100, "Khu A - Kệ 02",
        "Bàn phím cơ switch Brown cao cấp"));

    // Sản phẩm có hạn sử dụng.
    danhSachSanPham.push_back(std::make_shared<SanPhamHanSuDung>(
        "SP03", "Sữa tươi tiệt trùng Vinamilk 1 lít", "Hộp", 28000, 39000, 58,
        "2026-10-10", "2026-11-20", 15, 300, "Khu B (lạnh) - Kệ 01", "Bảo quản ở nhiệt độ 4-6 độ C"));
    danhSachSanPham.push_back(std::make_shared<SanPhamHanSuDung>(
        "SP04", "Bánh mì sandwich bơ Kinh Đô", "Túi", 15000, 24000, 4,
        "2026-10-20", "2026-10-28", 10, 100, "Khu B - Kệ 02", "Bánh mì tươi - sắp hết hạn trong tuần"));

    // Sản phẩm bán theo cân.
    danhSachSanPham.push_back(std::make_shared<SanPhamTheoCan>(
        "SP05", "Gạo thơm đặc sản ST25 thượng hạng", "Kg", 32000, 42000, 110.4, 5.0, 0.01,
        20, 500, "Khu C - Kệ 01", "Gạo dẻo ngon, chất lượng cao"));
    danhSachSanPham.push_back(std::make_shared<SanPhamTheoCan>(
        "SP06", "Thịt ba chỉ bò Úc nhập khẩu", "Kg", 180000, 250000, 3.5, 1.0, 0.02,
        10, 100, "Khu B (đông lạnh) - Kệ 03", "Thịt bò cuộn thái lát đông lạnh"));

    // 3. Phiếu nhập kho mẫu.
    PhieuNhapKho pn("PN001", "2026-10-24 09:30:00", "Công ty Cổ phần Sữa Việt Nam", "Nguyễn Văn Kho", "Nhập hàng đầu tháng");
    ChiTietNhapKho ct1 = {"CTN01", "PN001", "SP03", "Sữa tươi tiệt trùng Vinamilk 1 lít", 50, 28000, 1400000, "2026-11-20"};
    ChiTietNhapKho ct2 = {"CTN02", "PN001", "SP01", "Bình giữ nhiệt inox 800 ml Lock&Lock", 20, 120000, 2400000, ""};
    pn.themChiTiet(ct1);
    pn.themChiTiet(ct2);
    danhSachPhieuNhap.push_back(pn);

    // 4. Hóa đơn mẫu.
    auto hd1 = std::make_shared<HoaDon>(
        "HD001", "2026-10-24 14:15:00", "ND04", "Lê Hoàng Khách Mua", "0934567890",
        "123 Đường Nguyễn Trãi, Q. Thanh Xuân, Hà Nội", "CHUYEN_KHOAN", "DA_GIAO", "DA_THANH_TOAN",
        "Trần Thị Bán Hàng", "Giao giờ hành chính");
    *hd1 += ChiTietHoaDon("CTHD01", "HD001", "SP01", "Bình giữ nhiệt inox 800 ml Lock&Lock", 1, 185000);
    *hd1 += ChiTietHoaDon("CTHD02", "HD001", "SP03", "Sữa tươi tiệt trùng Vinamilk 1 lít", 2, 39000);
    danhSachHoaDon.push_back(hd1);

    auto hd2 = std::make_shared<HoaDon>(
        "HD002", "2026-10-25 10:00:00", "ND04", "Lê Hoàng Khách Mua", "0934567890",
        "123 Đường Nguyễn Trãi, Q. Thanh Xuân, Hà Nội", "TIEN_MAT", "CHO_XAC_NHAN", "CHUA_THANH_TOAN",
        "Trực tuyến", "Đơn đặt qua web");
    *hd2 += ChiTietHoaDon("CTHD03", "HD002", "SP05", "Gạo thơm đặc sản ST25 thượng hạng", 10, 42000);
    danhSachHoaDon.push_back(hd2);

    // 5. Phiếu kiểm kê mẫu.
    PhieuKiemKe kk1 = {"KK001", "2026-10-23 17:00:00", "Nguyễn Văn Kho", "SP02", "Bàn phím cơ chơi game E-Dra EK387", 9, 8, -1, "Hao hụt do trưng bày", "DIEU_CHINH_GIAM"};
    danhSachKiemKe.push_back(kk1);
}

bool CoSoDuLieu::luuXuongDia() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    loiLuuGanNhat.clear();
    std::error_code fsError;
    auto parentDir = std::filesystem::path(duongDanFile).parent_path();
    if (!parentDir.empty()) std::filesystem::create_directories(parentDir, fsError);
    if (fsError) { loiLuuGanNhat = "Không tạo được thư mục dữ liệu: " + fsError.message(); return false; }
    const std::filesystem::path target(duongDanFile);
    const std::filesystem::path temp = target.string() + ".tmp";
    const std::filesystem::path backup = target.string() + ".bak";
    std::filesystem::remove(temp, fsError); fsError.clear();
    std::ofstream out(temp, std::ios::trunc | std::ios::binary);
    if (!out.is_open()) { loiLuuGanNhat = "Không mở được tệp dữ liệu để ghi: " + duongDanFile; return false; }

    // Lưu dữ liệu đầy đủ dưới dạng JSON.
    out << "{\n";
    
    // Người dùng.
    out << "\"nguoiDung\": [\n";
    for (size_t i = 0; i < danhSachNguoiDung.size(); ++i) {
        auto nd = danhSachNguoiDung[i];
        out << "  {\"ma\":\"" << jsonEscape(nd->layMaNguoiDung()) << "\","
            << "\"user\":\"" << jsonEscape(nd->layTenDangNhap()) << "\","
            << "\"pass\":\"" << jsonEscape(nd->layMatKhau()) << "\","
            << "\"ten\":\"" << jsonEscape(nd->layHoTen()) << "\","
            << "\"email\":\"" << jsonEscape(nd->layEmail()) << "\","
            << "\"sdt\":\"" << jsonEscape(nd->laySoDienThoai()) << "\","
            << "\"vaiTro\":\"" << nd->layTenVaiTro() << "\"," 
            << "\"trangThai\":\"" << nd->layTrangThai() << "\",";
        auto kh = std::dynamic_pointer_cast<KhachHang>(nd);
        if (kh) out << "\"diemTichLuy\":" << kh->layDiemTichLuy(); else out << "\"diemTichLuy\":0";
        out << "}";
        if (i + 1 < danhSachNguoiDung.size()) out << ",";
        out << "\n";
    }
    out << "],\n";

    // Sản phẩm.
    out << "\"sanPham\": [\n";
    for (size_t i = 0; i < danhSachSanPham.size(); ++i) {
        out << "  " << danhSachSanPham[i]->xuatThongTinJSON();
        if (i + 1 < danhSachSanPham.size()) out << ",";
        out << "\n";
    }
    out << "],\n";

    // Phiếu nhập kho.
    out << "\"phieuNhap\": [\n";
    for (size_t i = 0; i < danhSachPhieuNhap.size(); ++i) {
        out << "  " << danhSachPhieuNhap[i].xuatJSON();
        if (i + 1 < danhSachPhieuNhap.size()) out << ",";
        out << "\n";
    }
    out << "],\n";

    // Hóa đơn.
    out << "\"hoaDon\": [\n";
    for (size_t i = 0; i < danhSachHoaDon.size(); ++i) {
        out << "  " << danhSachHoaDon[i]->xuatJSON();
        if (i + 1 < danhSachHoaDon.size()) out << ",";
        out << "\n";
    }
    out << "],\n";

    // Kiểm kê.
    out << "\"kiemKe\": [\n";
    for (size_t i = 0; i < danhSachKiemKe.size(); ++i) {
        out << "  " << danhSachKiemKe[i].xuatJSON();
        if (i + 1 < danhSachKiemKe.size()) out << ",";
        out << "\n";
    }
    out << "],\n\"giaoDichKho\": [\n";
    for (size_t i = 0; i < danhSachGiaoDichKho.size(); ++i) {
        out << "  " << danhSachGiaoDichKho[i].xuatJSON();
        if (i + 1 < danhSachGiaoDichKho.size()) out << ",";
        out << "\n";
    }
    out << "],\n\"nhaCungCap\": [\n";
    for (size_t i = 0; i < danhSachNhaCungCap.size(); ++i) {
        out << "  " << danhSachNhaCungCap[i].xuatJSON();
        if (i + 1 < danhSachNhaCungCap.size()) out << ",";
        out << "\n";
    }
    out << "]\n";

    out << "}\n";
    out.close();
    if (out.fail()) { std::filesystem::remove(temp, fsError); loiLuuGanNhat = "Ghi tệp dữ liệu thất bại: " + duongDanFile; return false; }
    const bool hadTarget = std::filesystem::exists(target, fsError) && !fsError;
    if (hadTarget) {
        std::filesystem::remove(backup, fsError); fsError.clear();
        std::filesystem::rename(target, backup, fsError);
        if (fsError) { std::filesystem::remove(temp, fsError); loiLuuGanNhat = "Không thể thay tệp dữ liệu hiện tại: " + duongDanFile; return false; }
    }
    std::filesystem::rename(temp, target, fsError);
    if (fsError) {
        if (hadTarget) { std::error_code restoreError; std::filesystem::rename(backup, target, restoreError); }
        std::filesystem::remove(temp, fsError);
        loiLuuGanNhat = "Không thể thay tệp dữ liệu tạm bằng tệp chính: " + duongDanFile;
        return false;
    }
    if (hadTarget) std::filesystem::remove(backup, fsError);
    return true;
}

std::string CoSoDuLieu::layLoiLuuGanNhat() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    return loiLuuGanNhat;
}

void CoSoDuLieu::docTuDia() {
    std::ifstream in(duongDanFile, std::ios::binary);
    std::string json((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto users=jsonObjects(json,"nguoiDung"), products=jsonObjects(json,"sanPham"), orders=jsonObjects(json,"hoaDon");
    if (users.empty() && products.empty() && orders.empty()) { napDuLieuMau(); luuXuongDia(); return; }
    danhSachNguoiDung.clear(); danhSachSanPham.clear(); danhSachHoaDon.clear();
    danhSachPhieuNhap.clear(); danhSachKiemKe.clear(); danhSachCanhBao.clear(); danhSachGiaoDichKho.clear(); danhSachNhaCungCap.clear();
    auto bump=[](const std::string& id,int& counter){try{size_t p=id.find_first_of("0123456789");if(p!=std::string::npos)counter=std::max(counter,std::stoi(id.substr(p)));}catch(...){}};
    for(const auto& o:users){
        auto role=jsonString(o,"vaiTro"); std::shared_ptr<NguoiDung> u;
        auto ma=jsonString(o,"ma"), user=jsonString(o,"user"), pass=jsonString(o,"pass"), ten=jsonString(o,"ten"), email=jsonString(o,"email"), sdt=jsonString(o,"sdt");
        if(role=="ADMIN")u=std::make_shared<QuanTriVien>(ma,user,pass,ten,email,sdt);
        else if(role=="QUAN_LY_KHO")u=std::make_shared<NguoiQuanLyKho>(ma,user,pass,ten,email,sdt);
        else if(role=="BAN_HANG")u=std::make_shared<NhanVienBanHang>(ma,user,pass,ten,email,sdt);
        else u=std::make_shared<KhachHang>(ma,user,pass,ten,email,sdt,jsonNumber(o,"diemTichLuy"));
        u->datTrangThai(jsonString(o,"trangThai","KICH_HOAT")); danhSachNguoiDung.push_back(u); bump(ma,demNguoiDung);
    }
    for(const auto& o:products){
        auto ma=jsonString(o,"maSP"), ten=jsonString(o,"tenSP"), dvt=jsonString(o,"donViTinh"), vitri=jsonString(o,"viTriKho"), mota=jsonString(o,"moTa"), loai=jsonString(o,"loaiSP");
        double gn=jsonNumber(o,"giaNhap"), gb=jsonNumber(o,"giaBan"), ton=jsonNumber(o,"soLuongTon"), mn=jsonNumber(o,"tonToiThieu"), mx=jsonNumber(o,"tonToiDa");
        std::shared_ptr<SanPham> sp;
        if(loai=="HAN_SU_DUNG")sp=std::make_shared<SanPhamHanSuDung>(ma,ten,dvt,gn,gb,ton,jsonString(o,"ngaySanXuat"),jsonString(o,"hanSuDung"),mn,mx,vitri,mota,jsonString(o,"hinhAnh"));
        else if(loai=="THEO_CAN")sp=std::make_shared<SanPhamTheoCan>(ma,ten,dvt,gn,gb,ton,jsonNumber(o,"trongLuong",1),jsonNumber(o,"heSoHaoHut",0.01),mn,mx,vitri,mota,jsonString(o,"hinhAnh"));
        else sp=std::make_shared<SanPhamThuong>(ma,ten,dvt,gn,gb,ton,mn,mx,vitri,mota,jsonString(o,"hinhAnh"));
        sp->datGiaVonBinhQuan(jsonNumber(o,"giaVonBinhQuan",gn));
        if (auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(sp)) {
            std::vector<SanPhamHanSuDung::LoHang> lots;
            for (const auto& lot : jsonObjects(o, "danhSachLo")) lots.push_back({jsonNumber(lot,"soLuong"),jsonString(lot,"ngaySanXuat"),jsonString(lot,"hanSuDung")});
            if (!lots.empty()) hsd->datCacLoHang(lots);
        }
        danhSachSanPham.push_back(sp);
    }
    for(const auto& o:orders){
        auto ma=jsonString(o,"maHoaDon"); auto hd=std::make_shared<HoaDon>(ma,jsonString(o,"ngayTao"),jsonString(o,"maKhachHang"),jsonString(o,"tenKhachHang"),jsonString(o,"soDienThoai"),jsonString(o,"diaChiGiaoHang"),jsonString(o,"phuongThucThanhToan"),jsonString(o,"trangThaiDon"),jsonString(o,"trangThaiThanhToan"),jsonString(o,"nguoiXuLy"),jsonString(o,"ghiChu"));
        for(const auto& c:jsonObjects(o,"danhSachChiTiet"))*hd += ChiTietHoaDon(jsonString(c,"maChiTiet"),ma,jsonString(c,"maSP"),jsonString(c,"tenSP"),jsonNumber(c,"soLuong"),jsonNumber(c,"donGia"));
        hd->datGiaTriTrucTiep(jsonNumber(o,"tongTienGoc"),jsonString(o,"loaiGiamGia"),jsonNumber(o,"tienGiamGia"),jsonString(o,"loaiThue"),jsonNumber(o,"tienThue"),jsonNumber(o,"tongTienThanhToan"));
        hd->datThoiDiemGiaoHang(static_cast<std::int64_t>(jsonNumber(o,"thoiDiemGiaoHang"))); hd->datDaHoanKhoTraHang(jsonBool(o,"daHoanKhoTraHang"));
        danhSachHoaDon.push_back(hd); bump(ma,demHoaDon);
    }
    for(const auto& o:jsonObjects(json,"phieuNhap")){
        auto id=jsonString(o,"maPhieu"); PhieuNhapKho pn(id,jsonString(o,"ngayNhap"),jsonString(o,"nhaCungCap"),jsonString(o,"nguoiLapPhieu"),jsonString(o,"ghiChu"));
        for(const auto& c:jsonObjects(o,"danhSachChiTiet")){ChiTietNhapKho ct={jsonString(c,"maChiTiet"),id,jsonString(c,"maSP"),jsonString(c,"tenSP"),jsonNumber(c,"soLuong"),jsonNumber(c,"donGiaNhap"),jsonNumber(c,"thanhTien"),jsonString(c,"hanSuDung")};pn.themChiTiet(ct);}
        pn.datTrangThai(jsonString(o,"trangThai","DA_DUYET"));danhSachPhieuNhap.push_back(pn);bump(id,demPhieuNhap);
    }
    for(const auto& o:jsonObjects(json,"kiemKe")){
        PhieuKiemKe kk={jsonString(o,"maKiemKe"),jsonString(o,"ngayKiemKe"),jsonString(o,"nguoiKiemKe"),jsonString(o,"maSP"),jsonString(o,"tenSP"),jsonNumber(o,"tonSoSach"),jsonNumber(o,"tonThucTe"),jsonNumber(o,"chenhLech"),jsonString(o,"lyDo"),jsonString(o,"cachXuLy")};
        danhSachKiemKe.push_back(kk);bump(kk.maKiemKe,demKiemKe);
    }
    for(const auto& o:jsonObjects(json,"giaoDichKho")){
        GiaoDichKho gd{jsonString(o,"maGiaoDich"),jsonString(o,"thoiGian"),jsonString(o,"loai"),
            jsonString(o,"maThamChieu"),jsonString(o,"nguoiThucHien"),jsonString(o,"maSP"),
            jsonString(o,"tenSP"),jsonString(o,"lyDo"),jsonNumber(o,"soLuong")};
        danhSachGiaoDichKho.push_back(gd); bump(gd.maGiaoDich,demGiaoDichKho);
    }
    for(const auto& o:jsonObjects(json,"nhaCungCap")){
        NhaCungCap ncc{jsonString(o,"maNCC"),jsonString(o,"ten"),jsonString(o,"soDienThoai"),
            jsonString(o,"diaChi"),jsonString(o,"email"),jsonString(o,"trangThai","DANG_HOP_TAC")};
        if (!ncc.maNCC.empty() && !ncc.ten.empty()) {
            danhSachNhaCungCap.push_back(ncc);
            bump(ncc.maNCC,demNhaCungCap);
        }
    }
    if (danhSachNhaCungCap.empty()) {
        danhSachNhaCungCap = nhaCungCapMau();
        demNhaCungCap = static_cast<int>(danhSachNhaCungCap.size());
    }
    // Password plaintext legacy records have been upgraded in-memory by NguoiDung construction.
    if (!luuXuongDia()) std::cerr << "Cảnh báo: không thể lưu dữ liệu đã chuyển đổi mật khẩu.\n";
}

std::string CoSoDuLieu::sinhMaHoaDon() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    demHoaDon++;
    std::ostringstream ss;
    ss << "HD" << std::setw(3) << std::setfill('0') << demHoaDon;
    return ss.str();
}

std::string CoSoDuLieu::sinhMaPhieuNhap() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    demPhieuNhap++;
    std::ostringstream ss;
    ss << "PN" << std::setw(3) << std::setfill('0') << demPhieuNhap;
    return ss.str();
}

std::string CoSoDuLieu::sinhMaKiemKe() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    demKiemKe++;
    std::ostringstream ss;
    ss << "KK" << std::setw(3) << std::setfill('0') << demKiemKe;
    return ss.str();
}

std::string CoSoDuLieu::sinhMaNguoiDung() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    demNguoiDung++;
    std::ostringstream ss;
    ss << "ND" << std::setw(2) << std::setfill('0') << demNguoiDung;
    return ss.str();
}

std::string CoSoDuLieu::sinhMaCanhBao() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    demCanhBao++;
    std::ostringstream ss;
    ss << "CB" << std::setw(3) << std::setfill('0') << demCanhBao;
    return ss.str();
}

// 1. Người dùng.
std::vector<std::shared_ptr<NguoiDung>> CoSoDuLieu::layDanhSachNguoiDung() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    return danhSachNguoiDung;
}

std::shared_ptr<NguoiDung> CoSoDuLieu::timNguoiDung(const std::string& username) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& nd : danhSachNguoiDung) {
        if (nd->layTenDangNhap() == username) return nd;
    }
    return nullptr;
}

std::shared_ptr<NguoiDung> CoSoDuLieu::timNguoiDungTheoEmail(const std::string& email) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& nd : danhSachNguoiDung) {
        if (nd->layEmail() == email) return nd;
    }
    return nullptr;
}

std::shared_ptr<NguoiDung> CoSoDuLieu::timNguoiDungTheoMa(const std::string& ma) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& nd : danhSachNguoiDung) {
        if (nd->layMaNguoiDung() == ma) return nd;
    }
    return nullptr;
}

bool CoSoDuLieu::themNguoiDung(std::shared_ptr<NguoiDung> nd) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& item : danhSachNguoiDung) {
        if (item->layTenDangNhap() == nd->layTenDangNhap() || item->layEmail() == nd->layEmail()) {
            return false;
        }
    }
    danhSachNguoiDung.push_back(nd);
    if (!luuXuongDia()) { danhSachNguoiDung.pop_back(); return false; }
    return true;
}

bool CoSoDuLieu::capNhatNguoiDung(const std::string& ma, const std::string& hoTen,
                                 const std::string& email, const std::string& sdt, const std::string& matKhau) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& nd : danhSachNguoiDung) {
        if (nd->layMaNguoiDung() == ma) {
            const std::string tenCu = nd->layHoTen(), emailCu = nd->layEmail(), sdtCu = nd->laySoDienThoai(), matKhauCu = nd->layMatKhau();
            nd->capNhatThongTin(hoTen, email, sdt);
            if (!matKhau.empty()) {
                nd->datMatKhau(matKhau);
            }
            if (!luuXuongDia()) { nd->capNhatThongTin(tenCu, emailCu, sdtCu); nd->datMatKhau(matKhauCu); return false; }
            return true;
        }
    }
    return false;
}

bool CoSoDuLieu::xoaNguoiDung(const std::string& ma) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto it = danhSachNguoiDung.begin(); it != danhSachNguoiDung.end(); ++it) {
        if ((*it)->layMaNguoiDung() == ma) {
            auto nguoiDungCu = *it;
            const size_t viTri = static_cast<size_t>(std::distance(danhSachNguoiDung.begin(), it));
            danhSachNguoiDung.erase(it);
            if (!luuXuongDia()) { danhSachNguoiDung.insert(danhSachNguoiDung.begin() + viTri, nguoiDungCu); return false; }
            return true;
        }
    }
    return false;
}

bool CoSoDuLieu::datTrangThaiNguoiDung(const std::string& ma, const std::string& trangThai) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    if (trangThai != "KICH_HOAT" && trangThai != "BI_KHOA") return false;
    for (auto& nd : danhSachNguoiDung) if (nd->layMaNguoiDung() == ma) {
        if (nd->coQuyenQuanTri() && trangThai == "BI_KHOA") return false;
        const std::string cu = nd->layTrangThai();
        nd->datTrangThai(trangThai); if (!luuXuongDia()) { nd->datTrangThai(cu); return false; } return true;
    }
    return false;
}

bool CoSoDuLieu::datMatKhauNguoiDung(const std::string& ma, const std::string& matKhau) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& nd : danhSachNguoiDung) if (nd->layMaNguoiDung() == ma) {
        const std::string cu = nd->layMatKhau();
        nd->datMatKhau(matKhau);
        if (!luuXuongDia()) { nd->datMatKhau(cu); return false; }
        return true;
    }
    return false;
}

// 2. Sản phẩm.
std::vector<std::shared_ptr<SanPham>> CoSoDuLieu::layDanhSachSanPham() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    return danhSachSanPham;
}

std::shared_ptr<SanPham> CoSoDuLieu::timSanPhamTheoMa(const std::string& ma) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& sp : danhSachSanPham) {
        if (sp->layMaSP() == ma) return sp;
    }
    return nullptr;
}

bool CoSoDuLieu::themSanPham(std::shared_ptr<SanPham> sp) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& item : danhSachSanPham) {
        if (item->layMaSP() == sp->layMaSP()) return false;
    }
    const size_t gdCu = danhSachGiaoDichKho.size(); const int demGdCu = demGiaoDichKho;
    danhSachSanPham.push_back(sp);
    if (sp->laySoLuongTon() > 0) ghiNhanGiaoDichKho("TON_DAU_KY", "KHOI_TAO", "System", sp->layMaSP(), sp->layTenSP(), sp->laySoLuongTon(), "Tồn kho ban đầu khi tạo sản phẩm");
    if (!luuXuongDia()) { danhSachSanPham.pop_back(); danhSachGiaoDichKho.resize(gdCu); demGiaoDichKho = demGdCu; return false; }
    kiemTraVaPhatCanhBaoTuDong();
    return true;
}

bool CoSoDuLieu::capNhatSanPham(const std::string& ma, const std::string& ten, const std::string& dvt,
                               double gNhap, double gBan, double minTon, double maxTon,
                               const std::string& viTri, const std::string& moTa,
                               const std::string& nsx, const std::string& hsd) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& sp : danhSachSanPham) {
        if (sp->layMaSP() == ma) {
            const std::string tenCu = sp->layTenSP(), dvtCu = sp->layDonViTinh(), viTriCu = sp->layViTriKho(), moTaCu = sp->layMoTa();
            const double gNhapCu = sp->layGiaNhap(), gBanCu = sp->layGiaBan(), minCu = sp->layTonToiThieu(), maxCu = sp->layTonToiDa();
            auto hsdCu = std::dynamic_pointer_cast<SanPhamHanSuDung>(sp);
            const std::string nsxCu = hsdCu ? hsdCu->layNgaySanXuat() : "", hanCu = hsdCu ? hsdCu->layHanSuDung() : "";
            sp->capNhatThongTin(ten, dvt, gNhap, gBan, minTon, maxTon, viTri, moTa);
            if (sp->layLoai() == LoaiSanPham::HAN_SU_DUNG && !hsd.empty()) {
                auto spHSD = std::dynamic_pointer_cast<SanPhamHanSuDung>(sp);
                if (spHSD) {
                    spHSD->capNhatHSD(nsx, hsd);
                }
            }
            if (!luuXuongDia()) {
                sp->capNhatThongTin(tenCu, dvtCu, gNhapCu, gBanCu, minCu, maxCu, viTriCu, moTaCu);
                if (hsdCu) hsdCu->capNhatHSD(nsxCu, hanCu);
                return false;
            }
            kiemTraVaPhatCanhBaoTuDong();
            return true;
        }
    }
    return false;
}

bool CoSoDuLieu::capNhatTonKho(const std::string& maSP, double delta) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& sp : danhSachSanPham) {
        if (sp->layMaSP() == maSP) {
            const double tonCu = sp->laySoLuongTon();
            auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(sp);
            const std::vector<SanPhamHanSuDung::LoHang> loCu = hsd ? hsd->layCacLoHang() : std::vector<SanPhamHanSuDung::LoHang>{};
            sp->capNhatSoLuongTon(delta);
            ghiNhanGiaoDichKho("HOAN_TAC_HUY", "UNDO", "System-Command", maSP,
                               sp->layTenSP(), delta, "Hoàn tác lệnh hủy đơn");
            const size_t gdCu = danhSachGiaoDichKho.size() - 1;
            const int demCu = demGiaoDichKho - 1;
            if (!luuXuongDia()) {
                sp->capNhatSoLuongTon(tonCu - sp->laySoLuongTon());
                if (hsd) hsd->datCacLoHang(loCu);
                danhSachGiaoDichKho.resize(gdCu); demGiaoDichKho = demCu;
                return false;
            }
            kiemTraVaPhatCanhBaoTuDong();
            return true;
        }
    }
    return false;
}

bool CoSoDuLieu::xoaSanPham(const std::string& ma) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (const auto& hd : danhSachHoaDon)
        for (const auto& ct : hd->layDanhSachChiTiet()) if (ct.layMaSP() == ma) return false;
    for (const auto& pn : danhSachPhieuNhap)
        for (const auto& ct : pn.layDanhSachChiTiet()) if (ct.maSP == ma) return false;
    for (const auto& gd : danhSachGiaoDichKho) if (gd.maSP == ma) return false;
    for (const auto& kk : danhSachKiemKe) if (kk.maSP == ma) return false;
    for (auto it = danhSachSanPham.begin(); it != danhSachSanPham.end(); ++it) {
        if ((*it)->layMaSP() == ma) {
            auto sanPhamCu = *it;
            const size_t viTri = static_cast<size_t>(std::distance(danhSachSanPham.begin(), it));
            danhSachSanPham.erase(it);
            if (!luuXuongDia()) { danhSachSanPham.insert(danhSachSanPham.begin() + viTri, sanPhamCu); return false; }
            return true;
        }
    }
    return false;
}

// 3. Phiếu nhập.
std::vector<PhieuNhapKho> CoSoDuLieu::layDanhSachPhieuNhap() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    return danhSachPhieuNhap;
}

bool CoSoDuLieu::themPhieuNhap(const PhieuNhapKho& phieu) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    if (phieu.layTrangThai() == "DA_DUYET") {
        std::unordered_map<std::string, double> soLuongTheoMa;
        for (const auto& ct : phieu.layDanhSachChiTiet()) soLuongTheoMa[ct.maSP] += ct.soLuong;
        for (const auto& [maSP, soLuong] : soLuongTheoMa) for (const auto& sp : danhSachSanPham)
            if (sp->layMaSP() == maSP && sp->laySoLuongTon() + soLuong > sp->layTonToiDa()) return false;
    }
    std::vector<std::pair<std::shared_ptr<SanPham>, double>> tonCu, vonCu;
    std::vector<std::pair<std::shared_ptr<SanPhamHanSuDung>, std::vector<SanPhamHanSuDung::LoHang>>> loCu;
    const size_t gdCu = danhSachGiaoDichKho.size(); const int demGdCu = demGiaoDichKho;
    danhSachPhieuNhap.push_back(phieu);

    if (phieu.layTrangThai() == "DA_DUYET") {
        for (const auto& ct : phieu.layDanhSachChiTiet()) {
            for (auto& sp : danhSachSanPham) {
                if (sp->layMaSP() == ct.maSP) {
                    const bool daLuuTrangThaiCu = std::any_of(tonCu.begin(), tonCu.end(),
                        [&](const auto& muc) { return muc.first == sp; });
                    if (!daLuuTrangThaiCu) {
                        tonCu.push_back({sp, sp->laySoLuongTon()});
                        vonCu.push_back({sp, sp->layGiaVonBinhQuan()});
                        if (auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(sp)) {
                            loCu.push_back({hsd, hsd->layCacLoHang()});
                        }
                    }
                    sp->nhapThemGiaVon(ct.soLuong, ct.donGiaNhap);
                    if (auto spHsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(sp)) spHsd->nhapLo(ct.soLuong, layNgayHienTai(), ct.hanSuDung);
                    else sp->capNhatSoLuongTon(ct.soLuong);
                    break;
                }
            }
        }
    }
    if (!luuXuongDia()) {
        danhSachPhieuNhap.pop_back();
        for (auto& x : tonCu) {
            if (auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(x.first)) hsd->capNhatSoLuongTon(x.second - hsd->laySoLuongTon());
            else x.first->datSoLuongTon(x.second);
        }
        for (auto& x : vonCu) x.first->datGiaVonBinhQuan(x.second);
        for (auto& x : loCu) x.first->datCacLoHang(x.second);
        danhSachGiaoDichKho.resize(gdCu); demGiaoDichKho = demGdCu;
        return false;
    }
    kiemTraVaPhatCanhBaoTuDong();
    return true;
}

bool CoSoDuLieu::duyetPhieuNhap(const std::string& maPhieu) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& phieu : danhSachPhieuNhap) {
        if (phieu.layMaPhieu() != maPhieu) continue;
        if (phieu.layTrangThai() != "CHO_DUYET") return false;
        std::vector<std::pair<std::shared_ptr<SanPham>, double>> tonCu, vonCu;
        std::vector<std::pair<std::shared_ptr<SanPhamHanSuDung>, std::vector<SanPhamHanSuDung::LoHang>>> loCu;
        const size_t gdCu = danhSachGiaoDichKho.size(); const int demGdCu = demGiaoDichKho;
        std::unordered_map<std::string, double> soLuongTheoMa;
        for (const auto& ct : phieu.layDanhSachChiTiet()) soLuongTheoMa[ct.maSP] += ct.soLuong;
        for (const auto& [maSP, soLuong] : soLuongTheoMa) for (const auto& sp : danhSachSanPham)
            if (sp->layMaSP() == maSP && sp->laySoLuongTon() + soLuong > sp->layTonToiDa()) return false;
        for (const auto& ct : phieu.layDanhSachChiTiet()) {
            for (auto& sp : danhSachSanPham) {
                if (sp->layMaSP() != ct.maSP) continue;
                const bool daLuuTrangThaiCu = std::any_of(tonCu.begin(), tonCu.end(),
                    [&](const auto& muc) { return muc.first == sp; });
                if (!daLuuTrangThaiCu) {
                    tonCu.push_back({sp, sp->laySoLuongTon()});
                    vonCu.push_back({sp, sp->layGiaVonBinhQuan()});
                    if (auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(sp)) {
                        loCu.push_back({hsd, hsd->layCacLoHang()});
                    }
                }
                sp->nhapThemGiaVon(ct.soLuong, ct.donGiaNhap);
                if (auto spHsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(sp)) spHsd->nhapLo(ct.soLuong, layNgayHienTai(), ct.hanSuDung);
                else sp->capNhatSoLuongTon(ct.soLuong);
                ghiNhanGiaoDichKho("NHAP", maPhieu, phieu.layNguoiLapPhieu(), ct.maSP, ct.tenSP, ct.soLuong, phieu.layGhiChu());
                break;
            }
        }
        const std::string trangThaiCu = phieu.layTrangThai();
        phieu.datTrangThai("DA_DUYET");
        if (!luuXuongDia()) {
            phieu.datTrangThai(trangThaiCu);
            for (auto& x : tonCu) {
                if (auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(x.first)) hsd->capNhatSoLuongTon(x.second - hsd->laySoLuongTon());
                else x.first->datSoLuongTon(x.second);
            }
            for (auto& x : vonCu) x.first->datGiaVonBinhQuan(x.second);
            for (auto& x : loCu) x.first->datCacLoHang(x.second);
            danhSachGiaoDichKho.resize(gdCu); demGiaoDichKho = demGdCu;
            return false;
        }
        kiemTraVaPhatCanhBaoTuDong();
        return true;
    }
    return false;
}

// 4. Hóa đơn.
std::vector<std::shared_ptr<HoaDon>> CoSoDuLieu::layDanhSachHoaDon() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    return danhSachHoaDon;
}

std::shared_ptr<HoaDon> CoSoDuLieu::timHoaDonTheoMa(const std::string& ma) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& hd : danhSachHoaDon) {
        if (hd->layMaHoaDon() == ma) return hd;
    }
    return nullptr;
}

bool CoSoDuLieu::themHoaDon(std::shared_ptr<HoaDon> hd) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    std::vector<std::pair<std::shared_ptr<SanPham>, double>> tonCu;
    std::vector<std::pair<std::shared_ptr<SanPhamHanSuDung>, std::vector<SanPhamHanSuDung::LoHang>>> loCu;
    const size_t soGiaoDichCu = danhSachGiaoDichKho.size();
    const int demGiaoDichCu = demGiaoDichKho;
    std::unordered_map<std::string, double> soLuongTheoMa;
    for (const auto& ct : hd->layDanhSachChiTiet()) soLuongTheoMa[ct.layMaSP()] += ct.laySoLuong();

    // Kiểm tra và giảm tồn kho an toàn.
    for (const auto& [maSP, soLuong] : soLuongTheoMa) {
        bool timThay = false;
        for (auto& sp : danhSachSanPham) {
            if (sp->layMaSP() == maSP) {
                timThay = true;
                std::string loi;
                if (!sp->kiemTraXuatKho(soLuong, loi)) {
                    return false; // Lỗi tồn kho hoặc hết hạn.
                }
                break;
            }
        }
        if (!timThay) return false;
    }

    // Trừ số lượng tồn.
    for (const auto& [maSP, soLuong] : soLuongTheoMa) {
        for (auto& sp : danhSachSanPham) {
            if (sp->layMaSP() == maSP) {
                tonCu.push_back({sp, sp->laySoLuongTon()});
                if (auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(sp)) loCu.push_back({hsd, hsd->layCacLoHang()});
                const double luongTieuHao = sp->tinhLuongTonTieuHao(soLuong);
                sp->capNhatSoLuongTon(-luongTieuHao);
                ghiNhanGiaoDichKho("XUAT_BAN", hd->layMaHoaDon(), hd->layMaKhachHang(), maSP,
                                   sp->layTenSP(), -luongTieuHao, "Đặt đơn hàng");
                break;
            }
        }
    }

    danhSachHoaDon.push_back(hd);
    if (!luuXuongDia()) {
        danhSachHoaDon.pop_back();
        for (auto& entry : tonCu) {
            if (auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(entry.first)) {
                hsd->capNhatSoLuongTon(entry.second - hsd->laySoLuongTon());
            } else entry.first->datSoLuongTon(entry.second);
        }
        for (auto& entry : loCu) entry.first->datCacLoHang(entry.second);
        danhSachGiaoDichKho.resize(soGiaoDichCu); demGiaoDichKho = demGiaoDichCu;
        return false;
    }
    kiemTraVaPhatCanhBaoTuDong();
    return true;
}

bool CoSoDuLieu::capNhatTrangThaiHoaDon(const std::string& maHD, const std::string& ttDon,
                                       const std::string& ttThanhToan, const std::string& nguoiXuLy) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& hd : danhSachHoaDon) {
        if (hd->layMaHoaDon() == maHD) {
            std::string trangThaiCu = hd->layTrangThaiDon();
            const std::string thanhToanCu = hd->layTrangThaiThanhToan();
            const std::string nguoiXuLyCu = hd->layNguoiXuLy();
            const std::int64_t thoiDiemGiaoCu = hd->layThoiDiemGiaoHang();
            const bool chuyenDonHopLe = ttDon.empty() ||
                (trangThaiCu == "CHO_XAC_NHAN" && (ttDon == "DA_XAC_NHAN" || ttDon == "DA_HUY")) ||
                (trangThaiCu == "DA_XAC_NHAN" && (ttDon == "DANG_GIAO" || ttDon == "DA_HUY")) ||
                (trangThaiCu == "DANG_GIAO" && ttDon == "DA_GIAO");
            if (!chuyenDonHopLe) return false;
            if (ttDon.empty() && (trangThaiCu == "DA_HUY" || trangThaiCu == "DA_TRA_HANG" || ttThanhToan.empty())) return false;
            if (ttThanhToan == "DA_THANH_TOAN" &&
                (hd->layTrangThaiThanhToan() == "DA_THANH_TOAN" || hd->layTrangThaiThanhToan() == "DA_HOAN_TIEN" ||
                 trangThaiCu == "DA_HUY" || trangThaiCu == "DA_TRA_HANG")) return false;
            if (ttThanhToan == "DA_THANH_TOAN" && ttDon.empty() &&
                (hd->layPhuongThucThanhToan() != "CHUYEN_KHOAN" || trangThaiCu != "DA_GIAO")) return false;
            if (ttThanhToan == "DA_HOAN_TIEN" &&
                (ttDon != "DA_HUY" || hd->layTrangThaiThanhToan() != "DA_THANH_TOAN")) return false;
            if (ttThanhToan != "" && ttThanhToan != "DA_THANH_TOAN" &&
                ttThanhToan != "DA_HOAN_TIEN" && ttThanhToan != "CHUA_THANH_TOAN") return false;
            if (!ttDon.empty()) hd->datTrangThaiDon(ttDon);
            if (ttDon == "DA_GIAO" && trangThaiCu != "DA_GIAO") {
                hd->datThoiDiemGiaoHang(static_cast<std::int64_t>(std::time(nullptr)));
            }
            if (!ttThanhToan.empty()) {
                hd->datTrangThaiThanhToan(ttThanhToan);
            }
            if (!nguoiXuLy.empty()) {
                hd->datNguoiXuLy(nguoiXuLy);
            }
            std::vector<std::pair<std::shared_ptr<SanPham>, double>> tonCu;
            std::vector<std::pair<std::shared_ptr<SanPhamHanSuDung>, std::vector<SanPhamHanSuDung::LoHang>>> loCu;
            const size_t gdCu = danhSachGiaoDichKho.size(); const int demGdCu = demGiaoDichKho;

            // Nếu chuyển sang DA_HUY và chưa hoàn kho thì hoàn lại tồn kho an toàn.
            if (ttDon == "DA_HUY" && trangThaiCu != "DA_HUY") {
                for (const auto& ct : hd->layDanhSachChiTiet()) {
                    for (auto& sp : danhSachSanPham) {
                        if (sp->layMaSP() == ct.layMaSP()) {
                            tonCu.push_back({sp, sp->laySoLuongTon()});
                            if (auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(sp)) loCu.push_back({hsd, hsd->layCacLoHang()});
                            sp->capNhatSoLuongTon(sp->tinhLuongTonTieuHao(ct.laySoLuong()));
                            ghiNhanGiaoDichKho("HOAN_HUY", maHD, nguoiXuLy, ct.layMaSP(), ct.layTenSP(),
                                               sp->tinhLuongTonTieuHao(ct.laySoLuong()), "Hoàn tồn khi hủy đơn");
                            break;
                        }
                    }
                }
            }
            if (!luuXuongDia()) {
                hd->datTrangThaiDon(trangThaiCu); hd->datTrangThaiThanhToan(thanhToanCu);
                hd->datNguoiXuLy(nguoiXuLyCu); hd->datThoiDiemGiaoHang(thoiDiemGiaoCu);
                for (auto& x : tonCu) {
                    if (auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(x.first)) hsd->capNhatSoLuongTon(x.second - hsd->laySoLuongTon());
                    else x.first->datSoLuongTon(x.second);
                }
                for (auto& x : loCu) x.first->datCacLoHang(x.second);
                danhSachGiaoDichKho.resize(gdCu); demGiaoDichKho = demGdCu;
                return false;
            }
            kiemTraVaPhatCanhBaoTuDong();
            return true;
        }
    }
    return false;
}

bool CoSoDuLieu::hoanTacHuyHoaDon(const std::string& maHD, const std::string& trangThaiDonCu,
                                  const std::string& trangThaiThanhToanCu) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    auto hdIt = std::find_if(danhSachHoaDon.begin(), danhSachHoaDon.end(), [&](const auto& hd) { return hd->layMaHoaDon() == maHD; });
    if (hdIt == danhSachHoaDon.end() || (*hdIt)->layTrangThaiDon() != "DA_HUY") return false;
    auto& hd = *hdIt;

    std::unordered_map<std::string, double> soLuongTheoMa;
    for (const auto& ct : hd->layDanhSachChiTiet()) soLuongTheoMa[ct.layMaSP()] += ct.laySoLuong();
    std::vector<std::pair<std::shared_ptr<SanPham>, double>> tonCu;
    std::vector<std::pair<std::shared_ptr<SanPhamHanSuDung>, std::vector<SanPhamHanSuDung::LoHang>>> loCu;
    std::vector<std::pair<std::shared_ptr<SanPham>, double>> luongTru;
    for (const auto& [maSP, soLuong] : soLuongTheoMa) {
        auto spIt = std::find_if(danhSachSanPham.begin(), danhSachSanPham.end(), [&](const auto& sp) { return sp->layMaSP() == maSP; });
        if (spIt == danhSachSanPham.end()) return false;
        const double canTru = (*spIt)->tinhLuongTonTieuHao(soLuong);
        if ((*spIt)->laySoLuongTon() < canTru) return false;
        luongTru.push_back({*spIt, canTru});
        tonCu.push_back({*spIt, (*spIt)->laySoLuongTon()});
        if (auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(*spIt)) loCu.push_back({hsd, hsd->layCacLoHang()});
    }
    const size_t gdCu = danhSachGiaoDichKho.size(); const int demGdCu = demGiaoDichKho;
    const std::string trangThaiHienTai = hd->layTrangThaiDon();
    const std::string thanhToanHienTai = hd->layTrangThaiThanhToan();
    for (const auto& [sp, canTru] : luongTru) {
        sp->capNhatSoLuongTon(-canTru);
        ghiNhanGiaoDichKho("HOAN_TAC_HUY", maHD, "System-Command", sp->layMaSP(), sp->layTenSP(), -canTru, "Hoàn tác lệnh hủy đơn");
    }
    hd->datTrangThaiDon(trangThaiDonCu);
    hd->datTrangThaiThanhToan(trangThaiThanhToanCu);
    if (!luuXuongDia()) {
        hd->datTrangThaiDon(trangThaiHienTai); hd->datTrangThaiThanhToan(thanhToanHienTai);
        for (auto& x : tonCu) {
            if (auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(x.first)) hsd->capNhatSoLuongTon(x.second - hsd->laySoLuongTon());
            else x.first->datSoLuongTon(x.second);
        }
        for (auto& x : loCu) x.first->datCacLoHang(x.second);
        danhSachGiaoDichKho.resize(gdCu); demGiaoDichKho = demGdCu;
        return false;
    }
    kiemTraVaPhatCanhBaoTuDong();
    return true;
}

bool CoSoDuLieu::yeuCauTraHang(const std::string& maHD, const std::string& maKhachHang, std::string& thongBao) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& hd : danhSachHoaDon) {
        if (hd->layMaHoaDon() != maHD) continue;
        if (hd->layMaKhachHang() != maKhachHang) { thongBao = "Đơn hàng không thuộc tài khoản của bạn."; return false; }
        if (hd->layTrangThaiDon() != "DA_GIAO" || hd->layDaHoanKhoTraHang()) { thongBao = "Đơn hàng không ở trạng thái có thể trả."; return false; }
        if (hd->layTrangThaiThanhToan() != "DA_THANH_TOAN") { thongBao = "Đơn hàng chưa được thanh toán, không thể hoàn tiền."; return false; }
        auto giao = hd->layThoiDiemGiaoHang();
        if (giao == 0 || std::time(nullptr) - giao > 24 * 60 * 60) { thongBao = "Đã quá hạn trả hàng 24 giờ kể từ lúc giao hàng."; return false; }
        const std::string trangThaiCu = hd->layTrangThaiDon();
        hd->datTrangThaiDon("CHO_KIEM_TRA_TRA_HANG");
        if (!luuXuongDia()) { hd->datTrangThaiDon(trangThaiCu); return false; }
        thongBao = "Đã tiếp nhận yêu cầu. Đơn hàng sẽ được nhân viên kiểm tra trước khi hoàn tiền và nhập lại kho.";
        return true;
    }
    thongBao = "Không tìm thấy đơn hàng.";
    return false;
}

bool CoSoDuLieu::xacNhanTraHang(const std::string& maHD, const std::string& nguoiDuyet, std::string& thongBao) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& hd : danhSachHoaDon) {
        if (hd->layMaHoaDon() != maHD) continue;
        if (hd->layTrangThaiDon() != "CHO_KIEM_TRA_TRA_HANG" || hd->layDaHoanKhoTraHang() || hd->layTrangThaiThanhToan() != "DA_THANH_TOAN") {
            thongBao = "Đơn không ở trạng thái cho phép duyệt trả hàng."; return false;
        }
        for (const auto& ct : hd->layDanhSachChiTiet()) {
            auto spIt = std::find_if(danhSachSanPham.begin(), danhSachSanPham.end(), [&](const auto& p) { return p->layMaSP() == ct.layMaSP(); });
            if (spIt == danhSachSanPham.end()) { thongBao = "Không tìm thấy sản phẩm trong đơn."; return false; }
            if ((*spIt)->laySoLuongTon() + (*spIt)->tinhLuongTonTieuHao(ct.laySoLuong()) > (*spIt)->layTonToiDa()) { thongBao = "Tồn kho vượt mức tối đa nếu nhập lại hàng."; return false; }
            auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(*spIt);
            if (hsd && hsd->daHetHan()) { thongBao = "Hàng đã hết hạn, không thể nhập lại."; return false; }
        }
        std::vector<std::pair<std::shared_ptr<SanPham>, double>> tonCu;
        std::vector<std::pair<std::shared_ptr<SanPhamHanSuDung>, std::vector<SanPhamHanSuDung::LoHang>>> loCu;
        const size_t gdCu = danhSachGiaoDichKho.size(); const int demGdCu = demGiaoDichKho;
        for (const auto& ct : hd->layDanhSachChiTiet()) for (auto& sp : danhSachSanPham) if (sp->layMaSP() == ct.layMaSP()) {
            double qty = sp->tinhLuongTonTieuHao(ct.laySoLuong());
            tonCu.push_back({sp, sp->laySoLuongTon()});
            if (auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(sp)) loCu.push_back({hsd, hsd->layCacLoHang()});
            sp->capNhatSoLuongTon(qty);
            ghiNhanGiaoDichKho("TRA_HANG", maHD, nguoiDuyet, ct.layMaSP(), ct.layTenSP(), qty, "Hàng đã được nhân viên kiểm tra và chấp nhận nhập lại");
            break;
        }
        const std::string trangThaiCu = hd->layTrangThaiDon(), thanhToanCu = hd->layTrangThaiThanhToan();
        const bool daHoanKhoCu = hd->layDaHoanKhoTraHang();
        hd->datDaHoanKhoTraHang(true); hd->datTrangThaiDon("DA_TRA_HANG"); hd->datTrangThaiThanhToan("DA_HOAN_TIEN");
        if (!luuXuongDia()) {
            hd->datDaHoanKhoTraHang(daHoanKhoCu); hd->datTrangThaiDon(trangThaiCu); hd->datTrangThaiThanhToan(thanhToanCu);
            for (auto& x : tonCu) {
                if (auto hsd = std::dynamic_pointer_cast<SanPhamHanSuDung>(x.first)) hsd->capNhatSoLuongTon(x.second - hsd->laySoLuongTon());
                else x.first->datSoLuongTon(x.second);
            }
            for (auto& x : loCu) x.first->datCacLoHang(x.second);
            danhSachGiaoDichKho.resize(gdCu); demGiaoDichKho = demGdCu;
            return false;
        }
        kiemTraVaPhatCanhBaoTuDong(); thongBao = "Đã duyệt trả hàng, hoàn tiền và cập nhật tồn kho."; return true;
    }
    thongBao = "Không tìm thấy đơn hàng."; return false;
}

// 5. Kiểm kê.
std::vector<PhieuKiemKe> CoSoDuLieu::layDanhSachKiemKe() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    return danhSachKiemKe;
}

bool CoSoDuLieu::themPhieuKiemKe(const PhieuKiemKe& kk) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    auto spIt = std::find_if(danhSachSanPham.begin(), danhSachSanPham.end(), [&](const auto& sp) { return sp->layMaSP() == kk.maSP; });
    if (spIt == danhSachSanPham.end() || kk.tonThucTe < 0 || kk.tonThucTe > (*spIt)->layTonToiDa()) return false;
    if ((*spIt)->layLoai() == LoaiSanPham::HAN_SU_DUNG && kk.tonThucTe > (*spIt)->laySoLuongTon()) return false;
    const double tonCu = (*spIt)->laySoLuongTon();
    auto hsdCu = std::dynamic_pointer_cast<SanPhamHanSuDung>(*spIt);
    const std::vector<SanPhamHanSuDung::LoHang> loCu = hsdCu ? hsdCu->layCacLoHang() : std::vector<SanPhamHanSuDung::LoHang>{};
    const size_t gdCu = danhSachGiaoDichKho.size(); const int demGdCu = demGiaoDichKho;
    danhSachKiemKe.push_back(kk);

    // Điều chỉnh lại số lượng tồn thực tế.
    for (auto& sp : danhSachSanPham) {
        if (sp->layMaSP() == kk.maSP) {
            sp->datSoLuongTon(kk.tonThucTe);
            ghiNhanGiaoDichKho("DIEU_CHINH_KIEM_KE", kk.maKiemKe, kk.nguoiKiemKe, kk.maSP,
                               kk.tenSP, kk.chenhLech, kk.lyDo);
            break;
        }
    }

    if (!luuXuongDia()) {
        danhSachKiemKe.pop_back();
        if (hsdCu) { hsdCu->capNhatSoLuongTon(tonCu - hsdCu->laySoLuongTon()); hsdCu->datCacLoHang(loCu); }
        else (*spIt)->datSoLuongTon(tonCu);
        danhSachGiaoDichKho.resize(gdCu); demGiaoDichKho = demGdCu;
        return false;
    }
    if (std::abs(kk.chenhLech) > 0.001) {
        std::string nd = "Chênh lệch kiểm kê sản phẩm " + kk.maSP + ": lệch " + std::to_string(kk.chenhLech) + ". Lý do: " + kk.lyDo;
        themCanhBao("CHENH_LECH_KHO", kk.maSP, kk.tenSP, nd);
    }
    kiemTraVaPhatCanhBaoTuDong();
    return true;
}

std::vector<GiaoDichKho> CoSoDuLieu::layDanhSachGiaoDichKho() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    return danhSachGiaoDichKho;
}

std::vector<NhaCungCap> CoSoDuLieu::layDanhSachNhaCungCap() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    return danhSachNhaCungCap;
}

bool CoSoDuLieu::themNhaCungCap(NhaCungCap ncc) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    if (ncc.ten.empty()) return false;
    for (const auto& item : danhSachNhaCungCap) if (item.ten == ncc.ten) return false;
    std::ostringstream id; id << "NCC" << std::setw(3) << std::setfill('0') << ++demNhaCungCap;
    ncc.maNCC = id.str(); ncc.trangThai = "DANG_HOP_TAC";
    danhSachNhaCungCap.push_back(ncc); if (!luuXuongDia()) { danhSachNhaCungCap.pop_back(); return false; } return true;
}

bool CoSoDuLieu::capNhatNhaCungCap(const NhaCungCap& ncc) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (const auto& item : danhSachNhaCungCap)
        if (item.maNCC != ncc.maNCC && item.ten == ncc.ten) return false;
    for (auto& item : danhSachNhaCungCap) if (item.maNCC == ncc.maNCC) {
        if (ncc.ten.empty()) return false;
        const NhaCungCap cu = item;
        item.ten = ncc.ten; item.soDienThoai = ncc.soDienThoai;
        item.diaChi = ncc.diaChi; item.email = ncc.email;
        if (!luuXuongDia()) { item = cu; return false; }
        return true;
    }
    return false;
}

bool CoSoDuLieu::datTrangThaiNhaCungCap(const std::string& maNCC, const std::string& trangThai) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    if (trangThai != "DANG_HOP_TAC" && trangThai != "NGUNG_HOP_TAC") return false;
    for (auto& item : danhSachNhaCungCap) if (item.maNCC == maNCC) {
        const std::string cu = item.trangThai;
        item.trangThai = trangThai; if (!luuXuongDia()) { item.trangThai = cu; return false; } return true;
    }
    return false;
}

// 6. Cảnh báo (Observer).
std::vector<ThongBaoCanhBao> CoSoDuLieu::layDanhSachCanhBao() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    return danhSachCanhBao;
}

void CoSoDuLieu::themCanhBao(const std::string& loai, const std::string& maSP, const std::string& tenSP, const std::string& noiDung) {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    ThongBaoCanhBao cb;
    cb.maCanhBao = sinhMaCanhBao();
    cb.thoiGian = layThoiGianHienTai();
    cb.loaiCanhBao = loai;
    cb.maSP = maSP;
    cb.tenSP = tenSP;
    cb.noiDung = noiDung;
    cb.daDoc = false;
    danhSachCanhBao.insert(danhSachCanhBao.begin(), cb);
    trungTamCanhBao.phatThongBao(cb);
}

void CoSoDuLieu::danhDauDaDocCanhBao() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& cb : danhSachCanhBao) {
        cb.daDoc = true;
    }
}

void CoSoDuLieu::kiemTraVaPhatCanhBaoTuDong() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    for (auto& sp : danhSachSanPham) {
        auto spHsd = sp->layLoai() == LoaiSanPham::HAN_SU_DUNG
            ? std::dynamic_pointer_cast<SanPhamHanSuDung>(sp)
            : nullptr;
        const bool sapHetHan = spHsd && spHsd->sapHetHan(7);

        // Xóa cảnh báo đã hết hiệu lực khi tồn kho phục hồi để không còn hiện cảnh báo cũ.
        danhSachCanhBao.erase(std::remove_if(danhSachCanhBao.begin(), danhSachCanhBao.end(),
            [&](const ThongBaoCanhBao& cb) {
                if (cb.maSP != sp->layMaSP()) return false;
                if (cb.loaiCanhBao == "HET_HANG") return !sp->sapHetHang();
                if (cb.loaiCanhBao == "SAP_HET_HAN") return !sapHetHan;
                return false;
            }), danhSachCanhBao.end());

        // Cảnh báo hết hàng/tồn dưới mức tối thiểu.
        if (sp->sapHetHang()) {
            bool daCo = false;
            for (const auto& cb : danhSachCanhBao) {
                if (cb.maSP == sp->layMaSP() && cb.loaiCanhBao == "HET_HANG") {
                    daCo = true;
                    break;
                }
            }
            if (!daCo) {
                std::string nd = "Sản phẩm '" + sp->layTenSP() + "' tồn kho còn " +
                                 std::to_string((int)sp->laySoLuongTon()) + " " + sp->layDonViTinh() +
                                 " (dưới mức tối thiểu " + std::to_string((int)sp->layTonToiThieu()) + ").";
                themCanhBao("HET_HANG", sp->layMaSP(), sp->layTenSP(), nd);
            }
        }

        // Cảnh báo cận hạn cho sản phẩm có hạn sử dụng.
        if (spHsd) {
            if (sapHetHan) {
                bool daCo = false;
                for (const auto& cb : danhSachCanhBao) {
                    if (cb.maSP == sp->layMaSP() && cb.loaiCanhBao == "SAP_HET_HAN") {
                        daCo = true;
                        break;
                    }
                }
                if (!daCo) {
                    std::string nd = "Sản phẩm '" + sp->layTenSP() + "' còn " +
                                     std::to_string(spHsd->tinhSoNgayConLai()) + " ngày là hết hạn (HSD: " +
                                     spHsd->layHanSuDung() + ")! Cần ưu tiên xuất trước (FEFO).";
                    themCanhBao("SAP_HET_HAN", sp->layMaSP(), sp->layTenSP(), nd);
                }
            }
        }
    }
}

// 7. Thống kê báo cáo.
std::string CoSoDuLieu::taoBaoCaoTongHopJSON() {
    std::lock_guard<std::recursive_mutex> lock(mutexDuLieu);
    double tongDoanhThu = 0.0;
    int donThanhCong = 0;
    int donChoXacNhan = 0;
    int donDaHuy = 0;

    for (const auto& hd : danhSachHoaDon) {
        if (hd->layTrangThaiDon() == "DA_GIAO" && hd->layTrangThaiThanhToan() == "DA_THANH_TOAN") {
            tongDoanhThu += hd->layTongTienThanhToan();
            donThanhCong++;
        }
        if (hd->layTrangThaiDon() == "CHO_XAC_NHAN") {
            donChoXacNhan++;
        }
        if (hd->layTrangThaiDon() == "DA_HUY") {
            donDaHuy++;
        }
    }

    double tongGiaTriTon = 0.0;
    int soLuongSanPhamCanhBao = 0;
    for (const auto& sp : danhSachSanPham) {
        tongGiaTriTon += (sp->layGiaVonBinhQuan() * sp->laySoLuongTon());
        if (sp->sapHetHang()) {
            soLuongSanPhamCanhBao++;
        }
    }

    std::ostringstream ss;
    ss << "{"
       << "\"tongDoanhThu\":" << std::fixed << std::setprecision(0) << tongDoanhThu << ","
       << "\"tongDonHang\":" << danhSachHoaDon.size() << ","
       << "\"donThanhCong\":" << donThanhCong << ","
       << "\"donChoXacNhan\":" << donChoXacNhan << ","
       << "\"donDaHuy\":" << donDaHuy << ","
       << "\"tongSoSanPham\":" << danhSachSanPham.size() << ","
       << "\"tongGiaTriTon\":" << std::fixed << std::setprecision(0) << tongGiaTriTon << ","
       << "\"soLuongCanhBao\":" << soLuongSanPhamCanhBao << ","
       << "\"soLuongNhapKho\":" << danhSachPhieuNhap.size() << ","
       << "\"soLuongKiemKe\":" << danhSachKiemKe.size()
       << "}";
    return ss.str();
}
