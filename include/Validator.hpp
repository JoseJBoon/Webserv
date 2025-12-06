/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   Validator.hpp                                       :+:    :+:           */
/*                                                      +:+                   */
/*   By: jstuhrin <jstuhrin@student.codam.nl>          +#+                    */
/*                                                    +#+                     */
/*   Created: 2025/12/02 10:35:50 by jstuhrin       #+#    #+#                */
/*   Updated: 2025/12/02 10:35:53 by jstuhrin       ########   odam.nl        */
/*                                                                            */
/* ************************************************************************** */


#ifndef VALIDATOR_HPP
# define VALIDATOR_HPP


class Validator
{
public:
  Validator(void);
  Validator(const Validator& other) = delete;
  Validator(const Validator&& other) noexcept = delete;
  Validator& operator=(const Validator& other) = delete;
  Validator& operator=(Validator&& other) noexcept = delete;
  ~Validator(void);

  void  validate(void);

private:

  

};

#endif
