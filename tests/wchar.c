// <wchar.h> strings, the multibyte conversions of <wchar.h>, <uchar.h> and
// <stdlib.h>, and <wctype.h>. Only the "C" locale behavior that all C
// libraries share is printed, so the output can come from the host.
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <uchar.h>
#include <wchar.h>
#include <wctype.h>

#include "wchar-test.h"

static void strings(void) {
  wchar_t buf[64];
  wcscpy(buf, L"hello");
  wcscat(buf, L", world");
  show("wcscat", buf);
  printf("wcslen %u\n", (unsigned)wcslen(buf));
  wcsncat(buf, L"!!!", 2);
  show("wcsncat", buf);
  wmemset(buf + 20, L'x', 3);
  wcsncpy(buf + 30, L"ab", 5);
  printf("wcsncpy %d %d %d\n", buf[30] == L'a', buf[32] == 0, buf[34] == 0);
  printf("wcscmp %d %d %d\n", wcscmp(L"abc", L"abd") < 0,
         wcscmp(L"b", L"a") > 0, wcscmp(L"same", L"same"));
  printf("wcsncmp %d %d\n", wcsncmp(L"abcx", L"abcy", 3),
         wcsncmp(L"ab", L"ac", 2) < 0);
  printf("wcscoll %d wmemcmp %d\n", wcscoll(L"a", L"b") < 0,
         wmemcmp(L"ab\0c", L"ab\0d", 4) < 0);
  printf("wcsxfrm %u\n", (unsigned)wcsxfrm(buf, L"xfrm", 64));
  show("wcsxfrm", buf);
  const wchar_t *s = L"find the needle in the stack";
  printf("wcschr %d wcsrchr %d\n", (int)(wcschr(s, L'e') - s),
         (int)(wcsrchr(s, L'e') - s));
  printf("wcschr nul %d missing %d\n", (int)(wcschr(s, 0) - s),
         wcschr(s, L'z') == NULL);
  printf("wcsstr %d %d %d\n", (int)(wcsstr(s, L"needle") - s),
         wcsstr(s, L"pin") == NULL, wcsstr(s, L"") == s);
  printf("wcsspn %u wcscspn %u\n", (unsigned)wcsspn(s, L"fnid "),
         (unsigned)wcscspn(s, L"xyzt"));
  printf("wcspbrk %d\n", (int)(wcspbrk(s, L"kh") - s));
  printf("wmemchr %d\n", (int)((wchar_t *)wmemchr(s, L'n', 10) - s));
  wmemcpy(buf, L"0123456789", 11);
  wmemmove(buf + 2, buf, 5);
  show("wmemmove", buf);
  wchar_t tok[] = L"  one,two;;three  ";
  wchar_t *state;
  for (wchar_t *t = wcstok(tok, L" ,;", &state); t;
       t = wcstok(NULL, L" ,;", &state))
    show("wcstok", t);
}

static void conversions(void) {
  printf("btowc %ld %d wctob %d %d\n", (long)btowc('A'), btowc(EOF) == WEOF,
         wctob(L'z'), wctob(0x20AC));
  printf("mbsinit %d\n", mbsinit(NULL));
  mbstate_t st;
  memset(&st, 0, sizeof st);
  wchar_t wc;
  size_t r = mbrtowc(&wc, "Q", 1, &st);
  printf("mbrtowc %u %ld\n", (unsigned)r, (long)wc);
  printf("mbrtowc nul %u empty %d\n", (unsigned)mbrtowc(&wc, "", 1, &st),
         mbrtowc(&wc, "x", 0, &st) == (size_t)-2);
  printf("mbrlen %u\n", (unsigned)mbrlen("abc", 3, &st));
  char mb[8];
  r = wcrtomb(mb, L'k', &st);
  printf("wcrtomb %u %c\n", (unsigned)r, mb[0]);
  errno = 0;
  r = wcrtomb(mb, 0x20AC, &st);
  printf("wcrtomb euro %d %d\n", r == (size_t)-1, errno == EILSEQ);

  const char *src = "multibyte";
  wchar_t wbuf[16];
  r = mbsrtowcs(wbuf, &src, 16, &st);
  printf("mbsrtowcs %u %d\n", (unsigned)r, src == NULL);
  show("mbsrtowcs", wbuf);
  src = "truncate";
  r = mbsrtowcs(wbuf, &src, 3, &st);
  printf("mbsrtowcs 3: %u rest %s\n", (unsigned)r, src);
  const wchar_t *wsrc = L"back";
  r = wcsrtombs(mb, &wsrc, sizeof mb, &st);
  printf("wcsrtombs %u %s %d\n", (unsigned)r, mb, wsrc == NULL);
  wsrc = L"a\x20AC";
  errno = 0;
  r = wcsrtombs(mb, &wsrc, sizeof mb, &st);
  printf("wcsrtombs euro %d %d\n", r == (size_t)-1, errno == EILSEQ);

  printf("mblen %d %d\n", mblen("x", 1), mblen("", 1));
  int k = mbtowc(&wc, "w", 1);
  printf("mbtowc %d %ld\n", k, (long)wc);
  k = wctomb(mb, L'm');
  printf("wctomb %d %c\n", k, mb[0]);
  printf("mbstowcs %u wcstombs %u\n", (unsigned)mbstowcs(wbuf, "four", 16),
         (unsigned)wcstombs(mb, L"five", sizeof mb));
  printf("wcstombs count %u\n", (unsigned)wcstombs(NULL, L"counted", 0));

  char16_t c16;
  char32_t c32;
  r = mbrtoc16(&c16, "u", 1, &st);
  printf("mbrtoc16 %u %u\n", (unsigned)r, (unsigned)c16);
  r = mbrtoc32(&c32, "U", 1, &st);
  printf("mbrtoc32 %u %lu\n", (unsigned)r, (unsigned long)c32);
  r = c16rtomb(mb, u'v', &st);
  printf("c16rtomb %u %c\n", (unsigned)r, mb[0]);
  r = c32rtomb(mb, U'V', &st);
  printf("c32rtomb %u %c\n", (unsigned)r, mb[0]);
}

static void classes(void) {
  static const char *names[] = {"alnum", "alpha", "blank", "cntrl",
                                "digit", "graph", "lower", "print",
                                "punct", "space", "upper", "xdigit"};
  static const wint_t chars[] = {L'a',  L'Z', L'5', L' ', L'\t',
                                 L'\n', L'!', L'f', 0x7F, 0};
  for (unsigned i = 0; i < 12; ++i) {
    wctype_t t = wctype(names[i]);
    printf("%-6s", names[i]);
    for (unsigned j = 0; j < sizeof chars / sizeof chars[0]; ++j)
      printf(" %d", iswctype(chars[j], t) != 0);
    printf("\n");
  }
  printf("wctype bad %d\n", wctype("bogus") == 0);
  printf("isw %d %d %d %d %d %d\n", iswalpha(L'q') != 0, iswdigit(L'7') != 0,
         iswspace(L'\v') != 0, iswupper(L'Q') != 0, iswxdigit(L'G') != 0,
         iswpunct(L'~') != 0);
  printf("tow %c %c %c %c\n", (char)towupper(L'a'), (char)towlower(L'B'),
         (char)towupper(L'1'), (char)towlower(L'z'));
  printf("towctrans %c %c %d\n", (char)towctrans(L'm', wctrans("toupper")),
         (char)towctrans(L'M', wctrans("tolower")), wctrans("x") == 0);
}

int main(void) {
  strings();
  conversions();
  classes();
  return 0;
}
