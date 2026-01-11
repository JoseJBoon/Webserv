/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   cstring.h                                          :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/06 13:31:45 by jboon         #+#    #+#                 */
/*   Updated: 2026/01/06 14:14:00 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef CSTRING_H_
#define CSTRING_H_

#include <stdbool.h>
#include <stddef.h>

typedef struct s_string
{
    char* s;
    size_t length;
    size_t capacity;
} t_string;

bool str_init(t_string* str, size_t capacity);
void str_free(t_string* str);
bool str_append(t_string* dst, const char* s);
bool strn_append(t_string* dst, const char* s, size_t length);
bool str_resize(t_string* dst, size_t new_capacity);
bool str_shrink(t_string* dst);
bool str_is_null_or_empty(t_string* s);

#endif  // CSTRING_H_
