<strong><kbd>Tiếng Việt</kbd> ✓</strong>  <a href="README.md"><kbd>English</kbd></a>

# Telex++

Gõ tiếng Việt trên Windows. Khi bạn gõ **đk** rồi nhấn phím cách, chữ đ vẫn được giữ nguyên. Với những từ có dấu hiệu gõ nhầm, bộ gõ có thể khôi phục các phím ban đầu.

| Phím gõ | Kết quả | Cách dùng |
| :--- | :--- | :--- |
| `ddawng` | đăng | Gõ một từ tiếng Việt |
| `ddk` · `ddt` · `ddc` · `ddvt` | đk · đt · đc · đvt | Giữ nguyên chữ viết tắt |
| `ddd` · `dddc` · `addd` | dd · ddc · add | Gõ thêm một chữ d để bỏ gạch ngang |

## Bắt đầu

1. [Tải gói ZIP cho Windows x64](https://github.com/wDrag/TelexPlusPlus/releases/tag/v1.4.3) hoặc [tự biên dịch mã nguồn](docs/Windows.md). Sao lưu thư mục hiện tại rồi thoát bộ gõ đang dùng. Giải nén toàn bộ gói ZIP vào một thư mục cố định và mở **Telex++.exe**.
2. Nhấp chuột phải vào biểu tượng ở khay hệ thống, chọn **Cài đặt Telex++…**. Trong nhóm **Điều khiển**, chọn **Tiếng Việt**, **Telex++** và **Unicode**. Trong thẻ **Gõ tắt**, tắt **Gõ nhanh** để thử các ví dụ ở trên.
3. Gõ `ddvt` rồi nhấn phím cách, gõ dấu câu hoặc nhấn Enter. Dùng phím tắt hoặc nhấp vào biểu tượng bộ gõ để chuyển giữa tiếng Việt và tiếng Anh.

Vào **Hệ thống → Giao diện** và chọn **Tiếng Việt** hoặc **English**. Lựa chọn này được lưu riêng, độc lập với chế độ gõ và kiểu gõ. Khi nâng cấp, giao diện vẫn dùng tiếng Việt nếu bạn chưa chọn ngôn ngữ khác.

Trong thẻ **Loại trừ**, kéo thả tệp `.exe` hoặc lối tắt `.lnk` trên máy, hoặc chọn **Thêm ứng dụng…**. Telex++ chỉ lưu tên tệp thực thi và bỏ qua cả phím gõ lẫn phím tắt trong các ứng dụng trùng tên.

## Những thay đổi chính so với OpenKey

- **Giữ chữ viết tắt ngắn.** Bộ gõ xét các phím trong từ hiện tại ngay trên máy. Một lỗi gõ ngắn vẫn có thể giống chữ viết tắt, còn chữ viết tắt dài đôi khi bị khôi phục.
- **Sửa ngay khi gõ.** Gõ lặp để hoàn tác dấu hoặc chữ ghép rồi viết tiếp. Dấu câu được giữ nguyên.
- **Chọn cách gõ theo ứng dụng.** Ứng dụng trong danh sách loại trừ nhận trực tiếp cả phím gõ lẫn phím tắt. Bảng cài đặt song ngữ tách riêng chế độ gõ, kiểu gõ và ngôn ngữ giao diện.

[Nhật ký thay đổi đầy đủ so với OpenKey](CHANGELOG.vi.md) · [Biên dịch, cài đặt và kiểm thử](docs/Windows.md)

**Telex++ 1.4.3 cho Windows x64** · [Cong Vinh Hoang (wDrag)](https://github.com/wDrag), ngày 22/12/2026. Kho này cung cấp mã nguồn. Bản dựng Windows đã được kiểm thử bằng dữ liệu mô phỏng và các cửa sổ Windows chạy ẩn.

## Giấy phép và ghi công

Tác phẩm gốc là [OpenKey](https://github.com/tuyenvm/OpenKey), bộ gõ tiếng Việt mã nguồn mở do **Mai Vũ Tuyên** phát triển. Bản thử nghiệm trước đây kế thừa [LibreKey của viethoavnm](https://github.com/viethoavnm/LibreKey/tree/b92b6b22332aa0d9c47b321dbad14687fe58d796). Cong Vinh Hoang viết lại ứng dụng Windows này trên nền [bộ xử lý gốc của OpenKey](ORIGIN.md). Tác giả OpenKey đề nghị các bản phân phối lại ghi rõ OpenKey là tác phẩm gốc. Việc ghi công không hàm ý các tác giả gốc bảo chứng cho Telex++.

Cảm ơn anh Mai Vũ Tuyên đã chia sẻ mã nguồn bộ xử lý tiếng Việt, phần xử lý bàn phím và các bảng mã. Nếu muốn, bạn có thể [ủng hộ trực tiếp tác giả Mai Vũ Tuyên](https://tuyenvm.github.io/donate.html).

[maivutuyen.91@gmail.com](mailto:maivutuyen.91@gmail.com) · [Mã nguồn](https://github.com/tuyenvm/OpenKey) · [Trang chủ](https://open-key.org/) · [Facebook](https://www.facebook.com/OpenKeyVN)

### Khi phân phối lại

OpenKey và Telex++ được phân phối theo [Giấy phép Công cộng GNU phiên bản 3](LICENSE), không kèm bảo hành. Xem đầy đủ điều kiện tại các điều 4–6.

- Giữ thông báo bản quyền, giấy phép và miễn trừ bảo hành. Gửi kèm bản giấy phép và giữ các thông báo pháp lý cần có trên giao diện.
- Ghi rõ nội dung và ngày sửa đổi ở vị trí dễ thấy. Áp dụng GPLv3 cho toàn bộ tác phẩm thuộc phạm vi giấy phép.
- Khi phân phối bản thực thi, cung cấp đầy đủ mã nguồn tương ứng theo một phương thức phù hợp tại Điều 6. Chẳng hạn, có thể cho tải mã nguồn đúng phiên bản tại cùng nơi tải bản thực thi, với quyền truy cập tương đương và không thu thêm phí. Hai tệp có thể tách riêng. Bạn không phải công bố những sửa đổi chỉ dùng riêng.

[Ghi công và điều khoản của bên thứ ba](THIRD_PARTY_NOTICES.md) · [Nội dung giấy phép](LICENSES/) · [Trích dẫn Telex++](CITATION.cff)
