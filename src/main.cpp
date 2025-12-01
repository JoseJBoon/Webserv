/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   main.cpp                                           :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/13 17:24:28 by jboon         #+#    #+#                 */
/*   Updated: 2025/11/21 18:36:52 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <iostream>

#include "Logger.hpp"
#include "webserv.hpp"
#include "Parser.hpp"

int main(int argc, char* argv[])
{
  setupSignals();

  if (load_configs(argc, argv) != EXIT_SUCCESS)
  {
    return (EXIT_FAILURE);
  }
  return (EXIT_SUCCESS);
}
