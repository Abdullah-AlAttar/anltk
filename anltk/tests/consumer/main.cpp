// anltk_algorithm.h needs the utfcpp headers; normalize_unicode needs utf8proc.
#include <anltk/anltk_algorithm.h>

#include <anltk/anltk.hpp>

int main() {
  const auto out = anltk::normalize_unicode(anltk::remove_tashkeel("بَسْمِ"),
                                            anltk::NormalizeMode::NFC);
  return out == "بسم" ? 0 : 1;
}
