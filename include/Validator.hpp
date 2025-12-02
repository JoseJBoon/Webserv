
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

private:
};

#endif