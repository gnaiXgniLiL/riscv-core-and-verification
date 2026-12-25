#include <klib.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

size_t strlen(const char *s) {
	size_t i = 0;
	while(s[i] != '\0'){
		i += 1;
	}
	return i;

}

char *strcpy(char *dst, const char *src) {
	char *ret = dst;
	while((*dst++ = *src++) != '\0');
	return ret;
}

char *strncpy(char *dst, const char *src, size_t n) {
	size_t i;
	for( i = 0; i < n && src[i] != '\0'; i++){
		dst[i] = src[i];
	}
	for(; i < n; i++){
		dst[i] = '\0';
	}
	return dst;
}

char *strcat(char *dst, const char *src) {
	size_t i = 0;
	while(dst[i] != '\0'){
		i++;
	}

	size_t j = 0;
	while (src[j] != '\0'){
		dst[i + j] = src[j];
		j++;
	}
	dst[i + j] = '\0';
	return dst;
}

int strcmp(const char *s1, const char *s2) {
	size_t i = 0;
	while (s1[i] == s2[i] && s1[i] != '\0'){
		i++;
	}

	return (unsigned char)s1[i] - (unsigned char)s2[i];
}

int strncmp(const char *s1, const char *s2, size_t n) {
	for(size_t i = 0; i < n; i++){
		if(s1[i] != s2[i]){
			return (unsigned char)s1[i] - (unsigned char)s2[i];
		}
		if(s1[i] == '\0'){
			return 0;
		}
	}
	return 0;
}

void *memset(void *s, int c, size_t n) {
	unsigned char *p = (unsigned char *)s;
	for (size_t i = 0; i < n; i++){
		p[i] = c;
	}
	return s;
}

void *memmove(void *dst, const void *src, size_t n) {
	unsigned char *d = (unsigned char *)dst;
	const unsigned char *s = (const unsigned char *)src;
	if(d < s){
		while(n--){
			*d++ = *s++;
		}
	}
	else if(d > s){
		d += n;
		s += n;
		while(n--){
			*--d = *--s;
		}
	}
	return dst;
}

void *memcpy(void *out, const void *in, size_t n) {
	unsigned char *d = (unsigned char *)out;
	const unsigned char *s = (const unsigned char *)in;
	while(n--){
		*d++ = *s++;
	}
	return out;
}

int memcmp(const void *s1, const void *s2, size_t n) {
	unsigned char *b1 = (unsigned char *)s1;
	const unsigned char *b2 = (const unsigned char *)s2;
	
	for(size_t i = 0; i < n; i++){
		if(b1[i] != b2[i]){
		 return (b1[i] - b2[i]);		 
		}
	}
	return 0;
}

char *strchr(const char *s, int c) {
  do {
    if (*s == c) return (char *)s;
    if (*s == '\0') break;
    s ++;
  } while (1);
  return NULL;
}

char *strrchr(const char *s, int c) {
  const char *p = s + strlen(s);
  do {
    if (*p == c) return (char *)p;
    if (s == p) break;
    p --;
  } while (1);
  return NULL;
}

#endif
