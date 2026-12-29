#include "document_model/html_control.h"
#include <charconv>
#include <cmath>
#include <cstdio>

namespace ruyijs::document_model {
bool ControlString(JSContext* cx, JS::HandleValue value, DomString* out) {
  if (!value.isNumber()) return String(cx, value, out);
  const double number = value.toNumber();
  if (std::isfinite(number) && std::trunc(number) == number && number >= INT32_MIN && number <= INT32_MAX)
    return String(cx, value, out);
  char buffer[400];
  const char* text = buffer;
  if (std::isnan(number)) text = "nan";
  else if (std::isinf(number)) text = number < 0 ? "-inf" : "inf";
  else {
    auto [ptr, ec] = std::to_chars(buffer, buffer + sizeof(buffer), number,
                                   std::chars_format::fixed, 6);
    if (ec == std::errc{}) *ptr = '\0'; else text = "0";
  }
  JS::RootedString string(cx, JS_NewStringCopyZ(cx, text));
  if (!string) return false;
  JS::RootedValue converted(cx, JS::StringValue(string));
  return String(cx, converted, out);
}
}
