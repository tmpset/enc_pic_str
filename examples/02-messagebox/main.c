/*
 * Example 2: MessageBox with regular strings (ANSI)
 *
 * This example demonstrates obfuscating strings used in Windows MessageBoxA calls.
 */

#include "pic_str.h"
#include <windows.h>

int main() {
  // Simple message box
  MessageBoxA(NULL, pic_str("This is an obfuscated message!"), pic_str("Example 2"), MB_OK | MB_ICONINFORMATION);

  // Message box with different icon
  MessageBoxA(NULL, pic_str("This string is hidden from static analysis."), pic_str("String Obfuscation"),
              MB_OK | MB_ICONEXCLAMATION);

  // Yes/No dialog
  int result =
      MessageBoxA(NULL, pic_str("Do you want to continue?"), pic_str("Confirmation"), MB_YESNO | MB_ICONQUESTION);

  if (result == IDYES) {
    MessageBoxA(NULL, pic_str("You clicked Yes!"), pic_str("Result"), MB_OK);
  } else {
    MessageBoxA(NULL, pic_str("You clicked No!"), pic_str("Result"), MB_OK);
  }

  return 0;
}
