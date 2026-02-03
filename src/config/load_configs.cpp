/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   load_configs.cpp                                    :+:    :+:           */
/*                                                      +:+                   */
/*   By: jstuhrin <jstuhrin@student.codam.nl>          +#+                    */
/*                                                    +#+                     */
/*   Created: 2025/12/02 10:47:44 by jstuhrin       #+#    #+#                */
/*   Updated: 2025/12/02 10:47:48 by jstuhrin       ########   odam.nl        */
/*                                                                            */
/* ************************************************************************** */

#include <fstream>
#include <iostream>
#include <sstream>

#include "config/Lexer.hpp"
#include "config/Parser.hpp"
#include "config/Validator.hpp"
#include "webserv.hpp"

static std::string readFile(const std::string& filename, bool* error)
{
  std::ifstream file(filename);
  if (!file)
  {
    std::cerr << "Error: cannot open file: " << filename << "\n";
    *error = true;
    return ("");
  }
  std::ostringstream stream;
  stream << file.rdbuf();
  std::string buffer = stream.str();
  return (buffer);
}

int LoadConfigs(int argc, char* argv[])
{
  if (argc < 2)
  {
    std::cerr << "Please provide path to config file. Valid input: ./webserv <config_file>" << std::endl;
    return (EXIT_FAILURE);
  }
  if (argc > 2)
  {
    std::cerr << "Please provide exactly one paramater. Valid input: ./webserv <config_file>" << std::endl;
    return (EXIT_FAILURE);
  }
  bool error = false;
  std::string buffer = readFile(argv[1], &error);
  if (error)
  {
    return (EXIT_FAILURE);
  }

  Lexer lexer(buffer);
  lexer.Lex();


  //lexer.PrintTokenList();
  Parser parser(lexer);
  Node* ast = parser.Parse();


  Validator validator(lexer, parser);
  validator.ValidateAst(*ast);

  lexer.PrintTokenList();
  lexer.PrintErrorNums();

  //parser.PrintDetailedAST();
  
  lexer.PrintConfigsDebug();

  (void)ast;
  return (EXIT_SUCCESS);
}
