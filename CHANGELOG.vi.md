<strong><kbd>Tiếng Việt</kbd> ✓</strong>  <a href="CHANGELOG.md"><kbd>English</kbd></a>

# Telex++ cho Windows · Nhật ký thay đổi

[Trở về hướng dẫn](README.vi.md)

## 1.4.3 · 22/12/2026 · [#1](https://github.com/wDrag/TelexPlusPlus/issues/1)

Cong Vinh Hoang đã sửa lỗi tự đổi chế độ gõ khi dùng Alt+Tab. Khi bạn hủy thao tác hoặc quay lại cùng cửa sổ, Telex++ giữ nguyên chế độ E hoặc V và bảng mã. Khi bạn chọn cửa sổ khác, Telex++ vẫn áp dụng các tùy chọn ghi nhớ theo ứng dụng mà bạn đã bật. Nếu bạn đổi chế độ bằng phím tắt, Telex++ ghi nhớ lựa chọn cho ứng dụng đang dùng lúc nhấn phím.

## 1.4.2 · 20/12/2026

Cong Vinh Hoang thiết kế lại cửa sổ cài đặt với năm thẻ theo giao diện Windows. Nhóm điều khiển và phím chuyển chế độ luôn hiển thị. Thẻ **Hệ thống** cho phép đổi ngôn ngữ giao diện và mở công cụ chuyển mã. Thẻ **Loại trừ** nhận tệp ứng dụng và lối tắt trên máy từ Explorer, đồng thời báo số mục đã thêm, trùng lặp và không được hỗ trợ.

## 1.4.1 · 20/12/2026

Cong Vinh Hoang đã căn giữa hai chữ **E** và **V** màu trắng trên biểu tượng ở khay hệ thống Windows và bo nhẹ các góc. Chế độ gõ tiếng Anh có nền xanh lam, còn chế độ gõ tiếng Việt có nền đỏ cam. Bạn vẫn có thể chọn nền xám cho cả hai. Cách gõ và phím tắt không thay đổi.

## 1.4.0 · 19/12/2026

Mốc so sánh là [OpenKey tại bản mã nguồn 89c2fd3](https://github.com/tuyenvm/OpenKey/tree/89c2fd3bf258562f2349f89b49d81e2f140c3fc3). Mai Vũ Tuyên cùng các cộng tác viên OpenKey phát triển bộ xử lý gốc. Cong Vinh Hoang viết ứng dụng Windows và thực hiện các thay đổi khi chỉnh sửa văn bản dưới đây.

### Chính tả và chỉnh sửa

- OpenKey có thể khôi phục phím gốc khi từ sai chính tả. Trước khi khôi phục, Telex++ xét xem người dùng có chủ ý viết tắt hay không. Chữ đ tạo từ hai phím d ở đầu từ có thể được giữ lại trước một hoặc hai phụ âm khác nhau, kể cả khi gõ xen chữ hoa và chữ thường. Từ có nguyên âm, phần sau dài hơn hoặc hai chữ d ở giữa vẫn theo quy tắc chính tả thông thường.
- Có thể gõ và bỏ dấu gạch ngang hoặc dấu mũ ngay cả sau một cụm chữ lạ. Nhấn cùng phím lần thứ ba để giữ hai chữ cái. Khi kết thúc từ, bộ gõ vẫn giữ kết quả hoàn tác dấu.
- Phím cách, dấu câu và Enter kết thúc từ nhất quán. Ngoặc vuông được giữ nguyên. Caps Lock không làm thay đổi dấu gõ bằng Shift.
- Nhấn Backspace để tiếp tục sửa từ ngay trước một dấu phân cách. Bộ gõ biết mỗi chữ đang hiển thị đã dùng những phím nào. Khi chuyển ô nhập liệu, bộ gõ xóa trạng thái đang gõ.

### Tích hợp Windows

- Có thể đổi ngôn ngữ của bảng cài đặt, khay hệ thống, phím tắt, bảng gõ tắt, danh sách loại trừ, công cụ chuyển mã và trang thông tin mà vẫn giữ chế độ gõ. Ngôn ngữ giao diện được lưu cho lần sau.
- Danh sách loại trừ so khớp tên tệp ứng dụng, không phân biệt hoa thường. Các ứng dụng này nhận trực tiếp cả phím gõ lẫn phím tắt. Bộ gõ vẫn có thể nhớ chế độ gõ và bảng mã ở các ứng dụng khác.
- Giữ phím tắt chỉ kích hoạt một lần. Tổ hợp chỉ gồm các phím bổ trợ có hiệu lực khi thả phím và được bỏ qua nếu có phím thường xen vào.
- Cách xử lý vùng chọn trên Chromium nhận diện thêm trình duyệt, gồm Vivaldi và Opera, không phân biệt hoa thường. Bộ gõ chỉ thay phần cuối từ đã thay đổi.
- Ứng dụng, mục khởi động cùng Windows và lối tắt mang tên **Telex++**. Ứng dụng đọc được thiết lập của người dùng từ phiên bản trước. Người dùng tự cập nhật ứng dụng.

### Nguồn gốc và kiểm thử

OpenKey đã có Telex, VNI, Simple Telex, kiểm tra chính tả, nhiều bảng mã, gõ tắt, ghi nhớ theo ứng dụng và chuyển mã. Xem [ghi công](ORIGIN.md) và [phạm vi kiểm thử trên Windows](docs/Windows.md). Quy tắc viết tắt đôi khi giữ nhầm lỗi gõ hoặc khôi phục nhầm chữ viết tắt.
