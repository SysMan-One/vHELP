/*
**  cvtwidth.c - differential test of help$cvtwidth() ($SCAN_FAO, X.01-14) against the code it replaced in HELP.C:
**
**	l_width = (unsigned) strtoul(l_num, NULL, 0);  if ( !l_width ) -> HELP$_IVQUAL
**
**  The old value of a legitimate input (a C number of base 0: decimal, octal "010", hexadecimal "0x28"; 1..4294967295) must be the same;
**  what the old code took as garbage must be refused now (listed as "intended").  Tests may use printf.
*/
#include	<stdio.h>
#include	<stdlib.h>
#include	<ctype.h>
#include	<errno.h>
#include	<string.h>
#include	<stdint.h>

#include	"helpdef.h"

static	int	s_fail, s_same, s_intended, s_refused, s_total;

static int s_legit (const char *a_s)
{
const char *p = a_s;

	if ( !*p )
		return	0;
	if ( (p[0] == '0') && ((p[1] == 'x') || (p[1] == 'X')) )
		{
		for ( p += 2; *p; p++ )
			if ( !isxdigit((unsigned char) *p) )	return 0;
		if ( !a_s[2] )	return 0;
		}
	else if ( (p[0] == '0') && p[1] )
		{
		for ( p++; *p; p++ )
			if ( (*p < '0') || (*p > '7') )	return 0;
		}
	else	for ( ; *p; p++ )
			if ( (*p < '0') || (*p > '9') )	return 0;
	if ( strlen(a_s) > 40 )
		return	0;
	errno = 0;
	return	(strtoull(a_s, NULL, 0) <= UINT32_MAX) && !errno && (strtoull(a_s, NULL, 0) != 0);	/* "0" is refused by both: not a width */
}

static void s_one (const char *a_s, size_t a_len)
{
char		l_buf[600];
unsigned	l_ov;
uint32_t	l_nv = 0xdeadbeef;
size_t		l_pos = 99999;
int		l_ook, l_nok;

	memcpy(l_buf, a_s, a_len);
	l_buf[a_len] = 0;
	s_total++;
	l_ov = (unsigned) strtoul(l_buf, NULL, 0);
	l_ook = (l_ov != 0);
	l_nok = 1 & help$cvtwidth(a_len, a_s, &l_nv, &l_pos);

	if ( !l_nok && l_nv != 0xdeadbeef )
		{ printf("FAIL: refused \"%s\" but wrote the value\n", l_buf); s_fail++; }
	if ( !l_nok && l_pos > a_len )
		{ printf("FAIL: \"%s\" position %zu beyond the input\n", l_buf, l_pos); s_fail++; }
	if ( l_nok && !l_nv )
		{ printf("FAIL: \"%s\" taken as 0\n", l_buf); s_fail++; }

	if ( l_ook && l_nok && l_ov == l_nv )
		{ s_same++; return; }
	if ( !l_ook && !l_nok )
		{ s_refused++; return; }
	if ( l_ook && !l_nok )
		{
		if ( s_legit(l_buf) && (strlen(l_buf) == a_len) )
			{ printf("FAIL: legitimate \"%s\" refused\n", l_buf); s_fail++; }
		else	{ s_intended++; printf("intended: old took \"%.40s\" as %u, new refuses it\n", l_buf, l_ov); }
		return;
		}
	printf("FAIL: \"%s\" old %u new %u\n", l_buf, l_ov, l_nv);
	s_fail++;
}

static const char *s_hostile [] = {
	"", " ", "0", "00", "0x10", "0X1f", "0x", "0X", "0x ", "0xg", "+3", "-1", "-0", " 3", "3 ", "3x", "x3", "abc", "3.5", "1e3", "08", "09", "010", "0777", "007",
	"4294967295", "4294967296", "4294967297", "8589934593", "18446744073709551615", "18446744073709551616", "99999999999999999999999999",
	"1,2", "(1)", "3\t", "\xc2\xb2", "\xd9\xa3", "\xff", NULL
};

int main (void)
{
char	l_buf[600];
static const char *l_fmt[] = { "%u", "0%o", "0x%x", "0X%X", "0x%08x", "00%o", NULL };
static const unsigned l_b[] = {1, 31, 32, 79, 80, 132, 512, 513, 1023, 1024, 65535, 65536, 999999, 2147483647u, 2147483648u, 4294967295u};

	for ( unsigned n = 0; n <= 700; n++ )
		for ( int f = 0; l_fmt[f]; f++ )
			{ int l = snprintf(l_buf, sizeof(l_buf), l_fmt[f], n); s_one(l_buf, (size_t) l); }
	for ( int i = 0; i < 16; i++ )
		for ( int f = 0; l_fmt[f]; f++ )
			{ int l = snprintf(l_buf, sizeof(l_buf), l_fmt[f], l_b[i]); s_one(l_buf, (size_t) l); }

	for ( int i = 0; s_hostile[i]; i++ )
		s_one(s_hostile[i], strlen(s_hostile[i]));

	s_one("5\n", 2);
	s_one("5\r", 2);
	s_one("5\0" "7", 3);
	s_one("57", 1);
	s_one("0x28", 3);
	memset(l_buf, '1', 500);
	s_one(l_buf, 500);
	memset(l_buf, '0', 500);
	s_one(l_buf, 500);
	l_buf[499] = '7';
	s_one(l_buf, 500);
	l_buf[0] = '0'; l_buf[1] = 'x'; l_buf[2] = '1';
	s_one(l_buf, 500);
	{ uint32_t v = 7; if ( 1 & help$cvtwidth(2, "ab", &v, NULL) || v != 7 ) { printf("FAIL: NULL pos\n"); s_fail++; } }

	printf("cvtwidth: %d cases, %d identical, %d refused by both, %d intended differences, %d FAILURES\n", s_total, s_same, s_refused, s_intended, s_fail);
	return	s_fail ? 1 : 0;
}
