# LibraVault fixes, December 2026

The bugs and loopholes fixed after the project was graded. Every row names the test in `tests/run_tests.py` that covers it.

## Security loopholes

| Problem | Fix | Test |
| --- | --- | --- |
| Passwords were readable in members.txt | Stored as salted PBKDF2-HMAC-SHA256 hashes. Older files are converted the first time the program starts | `plain_passwords_are_replaced_on_start`, `new_password_is_not_stored_as_text` |
| Unlimited password guesses | The program closes after 5 failed logins | `login_attempts_are_limited` |
| Any password was accepted for a new member | At least 8 characters | `short_password_is_refused` |
| Typing `\|` in a value added extra fields to the data files | `\|` is refused | `separator_cannot_be_typed` |
| Control characters could be saved and later change what the screen shows | Control characters are refused | `control_characters_cannot_be_typed` |
| `ALICE` could be registered next to `alice`, and an ISBN could be added twice, with or without dashes | Both are refused | `duplicates_are_refused` |
| A book or member could be removed during an open loan, so the loan could never be returned | Refused until the book is returned. Staff can now return a book for another member | `cannot_remove_book_with_open_loan`, `cannot_remove_member_with_open_loan`, `staff_can_return_for_a_member` |

## Crashes and endless loops

| Problem | Fix | Test |
| --- | --- | --- |
| Removing your own account and then using the program crashed it | You cannot remove the account you are logged in with | `cannot_remove_own_account` |
| Adding a member after M999, or after an ID such as `Mabc`, crashed | IDs continue with M1000, and other formats are skipped | `member_numbers` |
| A blank or damaged line in bookinfo.txt crashed the program at start | Blank lines are skipped. Damaged lines are reported with their line number | `damaged_files_are_reported_and_kept`, `blank_lines_and_notepad_marker` |
| The program printed forever when input ended | It closes | `input_can_end_anywhere` |

## Wrong results and lost data

| Problem | Fix | Test |
| --- | --- | --- |
| The project folder name ended in a space, which Windows does not allow, so Git for Windows could not check it out | Folder renamed | The Windows test run |
| On Linux and Mac, staff lost staff access because of Windows line endings, and the next save made that permanent | Line endings are handled on every system | `staff_keep_access_with_windows_line_endings` |
| Returning a book could close the loan of another book with the same title | Loans store the ISBN. It is filled in for older loans when only one book has that title | `same_title_books_are_kept_apart`, `old_transactions_without_isbn_still_work` |
| Dates such as 2025-02-31 were accepted, and due or return dates could be before the loan | Only real dates in a possible order are accepted | `dates_are_checked` |
| Damaged member lines silently became user accounts | Reported, and the files are left alone | `damaged_files_are_reported_and_kept` |
| A failed save could empty a data file | New data goes to a temporary file first, and replaces the old file only when it is complete | `failed_save_keeps_old_file` |
| A missing transactions.txt was treated as no loans | Reported, and the program closes | `missing_file_is_reported` |
| `2abc` was read as 2, and the rest was passed to the next question | The whole line must be a number | `numbers_must_be_whole_numbers`, `bad_menu_choices` |

`random_sessions_keep_the_data_consistent` also runs 160 random sessions. After each one it checks that copies, loans, books and members still agree, and that the saved files load again.

## Limits that remain

- Anyone who can open the .txt files can edit them, for example to make an account staff. Preventing that needs a server or a database with its own access control.
- The 5 login attempts start again when the program is restarted.
- Passwords are visible on screen while they are typed.
- The person at the keyboard types the dates, so they can enter a wrong but possible date.
- One member can check out several copies of the same book.
- The three data files are saved one after another. If the computer stops between them, they can disagree.
- Only one copy of the program should run at a time.
- Older commits in this repository still contain the original sample passwords. Do not use them anywhere else.
