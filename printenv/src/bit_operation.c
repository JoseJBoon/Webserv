/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   bit_operation.c                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/08 10:05:22 by jboon         #+#    #+#                 */
/*   Updated: 2026/01/08 10:27:16 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <stdint.h>

///@brief Round up to the next highest power of 2
///@note source: https://graphics.stanford.edu/~seander/bithacks.html#RoundUpPowerOf2
uint32_t next_pot(uint32_t n)
{
  n--;
  n |= n >> 1;
  n |= n >> 2;
  n |= n >> 4;
  n |= n >> 8;
  n |= n >> 16;
  n++;
  return (n);
}
