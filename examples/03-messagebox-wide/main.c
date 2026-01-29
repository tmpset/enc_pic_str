/*
 * Example 3: MessageBox with wide strings (Unicode)
 *
 * This example demonstrates obfuscating wide character strings (wchar_t)
 * used in Windows MessageBoxW calls. Wide strings support full Unicode.
 */

#include "pic_str.h"
#include <windows.h>

int main() {
  // Simple wide string message box
  MessageBoxW(NULL, pic_str(L"This is a wide character string!"), pic_str(L"Example 3"), MB_OK | MB_ICONINFORMATION);

  // Unicode characters (emoji, symbols)
  MessageBoxW(NULL, pic_str(L"Unicode support: \u2764 \u263A \u2605 \u2602"), pic_str(L"Unicode Demo"),
              MB_OK | MB_ICONINFORMATION);

  // Chinese characters
  MessageBoxW(NULL,
              pic_str(L"\u4F60\u597D\u4E16\u754C"), // "Hello World" in Chinese
              pic_str(L"\u6D4B\u8BD5"),             // "Test" in Chinese
              MB_OK);

  // Mixed content
  MessageBoxW(NULL, pic_str(L"Mixed: ABC \u2022 \u4E2D\u6587 \u2022 123"), pic_str(L"Wide String Obfuscation"),
              MB_OK | MB_ICONEXCLAMATION);

  return 0;
}
