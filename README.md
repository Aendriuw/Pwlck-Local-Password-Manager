# Pwlck - Local Password Manager

Pwlck is a password manager for Linux, written in modern C++. Your passwords stay on
your own computer.

**This project is not finished. Do not store real passwords in it yet.**

## What is built so far

**A first command**

- `pwlck -h` or `pwlck --help` shows the help message.
- An unknown option shows an error.

This is the only thing you can do from the terminal for now. The parts below
exist in the code, but there are no commands for them yet.

**A list of accounts**

- Each account has a domain (for example `example.com`), a username and a
  password.
- You can add, find and remove accounts, and list their domains and usernames.
- One domain can have many accounts, but each username only once.
- Bad input is refused, such as empty fields or line breaks.

**Saving and loading**

- The accounts can be saved to a file and loaded back. The file is in the JSON
  format.
- Only your Linux user can read the saved file.
- If saving fails, the old file is not damaged.
- If a file is broken or has wrong data, nothing is loaded from it.

**The file is not encrypted yet.** Anyone who can open it can read the
passwords.

## What I am building now

**Encryption.** The saved file will be locked with one master password. Without
that password, nobody should be able to read the file or change it without being
noticed.

The plan is to use the [libsodium](https://doc.libsodium.org/) library, with
Argon2id to turn the master password into a key, and XChaCha20-Poly1305 to
encrypt the data.

## How to build it

You need a C++20 compiler, CMake and the nlohmann/json library. On Debian-based
systems:

```sh
sudo apt install g++ cmake nlohmann-json3-dev
```

Then, inside the project folder:

```sh
cmake -S . -B build
cmake --build build
./build/pwlck --help
```
