/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   Validator.hpp                                       :+:    :+:           */
/*                                                      +:+                   */
/*   By: jstuhrin <jstuhrin@student.codam.nl>          +#+                    */
/*                                                    +#+                     */
/*   Created: 2025/12/17 15:27:41 by jstuhrin       #+#    #+#                */
/*   Updated: 2025/12/17 15:27:43 by jstuhrin       ########   odam.nl        */
/*                                                                            */
/* ************************************************************************** */


#ifndef VALIDATOR_HPP
#define VALIDATOR_HPP

#include "Lexer.hpp"
#include "Parser.hpp"

class Validator
{
public:
  Validator();
  Validator(const Validator& other) = delete;
  Validator(Validator&& other) = delete;
  Validator& operator=(const Validator& other) = delete;
  Validator& operator=(Validator&& other) = delete;
  ~Validator() = default;

  bool ValiadateAst(Node& ast);

private:
  bool error_ = false;
};

#endif