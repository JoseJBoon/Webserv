/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   cstring.c                                          :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/06 13:39:08 by jboon         #+#    #+#                 */
/*   Updated: 2026/01/08 10:27:45 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "cstring.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "bit_operation.h"

bool str_init(t_string* str, size_t capacity)
{
  str->s = malloc(capacity * sizeof(char));
  str->length = 0;
  str->capacity = capacity;

  if (str->s != NULL)
  {
    if (capacity > 0)
      *str->s = '\0';
    return true;
  }

  // malloc(0) could return NULL on different platforms
  return (str->s == NULL && capacity == 0);
}

void str_free(t_string* str)
{
  free(str->s);
  str->s = NULL;
  str->length = 0;
  str->capacity = 0;
}

bool str_append(t_string* dst, const char* s)
{
  return strn_append(dst, s, strlen(s));
}

bool strn_append(t_string* dst, const char* s, size_t length)
{
  if (dst->s == NULL && !str_init(dst, length + 1))
    return false;

  size_t new_length = dst->length + length + 1;
  if (dst->capacity < new_length)
  {
    size_t new_capacity = dst->capacity << 1;
    if (new_capacity < new_length)
      new_capacity = new_length;
    if (!str_resize(dst, new_capacity))
      return false;
  }

  memmove(dst->s + dst->length, s, length);
  dst->length = new_length - 1;
  dst->s[dst->length] = '\0';
  return true;
}

bool str_resize(t_string* dst, size_t new_capacity)
{
  char* new_s = malloc(new_capacity * sizeof(char));
  if (new_s == NULL)
    return false;

  if (dst->length > 0)
    memmove(new_s, dst->s, dst->length + 1);

  free(dst->s);
  dst->s = new_s;
  dst->capacity = new_capacity;
  return true;
}

bool str_shrink(t_string* dst)
{
  if ((dst->length + 1) < dst->capacity)
    return str_resize(dst, dst->length + 1);
  return true;
}

bool str_is_null_or_empty(t_string* s)
{
  return (s->s == NULL || *s->s == '\0');
}
