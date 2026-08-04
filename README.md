# 🏦 AL Diamond Bank — Console Banking System

A feature-complete **banking simulation** built in C++ for the Windows console — designed to look and feel like a real banking terminal, with colored output, boxed menus, loading animations, and printed transaction receipts. No database, no external libraries — just the C++ standard library and the Windows console API.

![Language](https://img.shields.io/badge/language-C%2B%2B17-blue)
![Platform](https://img.shields.io/badge/platform-Windows-lightgrey)
![License](https://img.shields.io/badge/license-MIT-green)
![Status](https://img.shields.io/badge/status-active-brightgreen)

---

## ✨ Features

| Category | Details |
|---|---|
| 👤 Account Management | Create accounts with name, father's name, CNIC, phone, and PIN |
| 🔐 Secure Login | PIN-based authentication with per-user session |
| 💰 Transactions | Deposit, withdraw, and transfer funds between accounts |
| 🧾 Receipts | Boxed transaction slips with amount, new balance, and timestamp |
| 📜 History | Full transaction log per account, saved to disk |
| 🔁 Forgot PIN | Self-service PIN reset via CNIC verification |
| 🛠️ Admin Panel | View/search/delete accounts, reset PINs, view total bank balance |
| ❌ Account Closure | Users can permanently close their own account |
| 🎨 Polished UI | Centered, color-coded console output with ASCII banner and animations |
| 💾 Persistence | Plain text file storage — no database required |

---

## 📸 Preview

```
+==========================================================+
|                       MAIN MENU                          |
+==========================================================+

  [1] Create a new account
  [2] Login to existing account
  [3] Forgot PIN
  [4] Admin panel
  [5] Exit

  Choose an option: _
```

*(Run the program to see it in full color with animations.)*

---

## 🛠️ Tech Stack

- **Language:** C++17
- **Console API:** `windows.h`, `conio.h`
- **Storage:** Flat text files (`accounts.txt`, `transactions_<phone>.txt`)
- **Dependencies:** None — standard library only

---

## 🚀 Getting Started

### Prerequisites
- Windows OS
- A C++ compiler ([MinGW](https://www.mingw-w64.org/) or MSVC / Visual Studio)

### Build

```bash
g++ bank_system.cpp -o bank_system.exe
```

### Run

```bash
bank_system.exe
```

> ⚠️ This project uses the Windows console API for colors, `cls`, and centered text, so it currently targets **Windows**. A cross-platform (ANSI escape code) version can be added on request.

---

## 📂 Project Structure

```
.
├── bank_system.cpp          # Main source file
├── accounts.txt              # Auto-generated: stores account records
├── transactions_<phone>.txt  # Auto-generated: per-user transaction history
└── README.md
```

---

## 🔑 Default Admin Credentials

| Field | Value |
|---|---|
| Password | `admin123` |

> Change the `ADMIN_PASS` constant in `admin_panel()` before deploying or sharing this project publicly.

---

## 🗺️ Roadmap / Ideas

- [ ] Cross-platform support (Linux/macOS via ANSI escape codes)
- [ ] Encrypted PIN storage instead of plain text
- [ ] Config file for initial deposit amount & admin password
- [ ] Export transaction history to CSV/PDF
- [ ] Interest calculation on savings accounts

---

## 🤝 Contributing

Contributions, issues, and feature requests are welcome. Feel free to open a pull request or issue.

## 📄 License

This project is licensed under the [MIT License](LICENSE).

---

<p align="center">Made with ❤️ using C++</p>
