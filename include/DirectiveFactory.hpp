
#ifndef DIRECTIVEFACTORY_HPP
# define DIRECTIVEFACTORY_HPP

/*
** Questions:
** 1. Which Dir structs do we need and which data members should they have?
** 2. Should the factory be a static class? Or should we make an interface and
**    inherit from that?
*/

# include "Parser.hpp"

# include <memory>

struct MainDir
{

};

struct ServerDir
{

};

struct LocationDir
{

};

struct HttpDir
{

};

struct EventsDir
{

};

class DirectiveFactory
{
public:
  DirectiveFactory(void);
  DirectiveFactory(const Lexer& other) = delete;
  DirectiveFactory(Lexer&& other) noexcept = delete;
  DirectiveFactory& operator=(const Lexer& other) = delete;
  DirectiveFactory& operator=(Lexer&& other) noexcept = delete;
  ~DirectiveFactory(void);

  std::unique_ptr<MainDir>     createMainDir(void);
  std::unique_ptr<ServerDir>   createServerDir(void);
  std::unique_ptr<LocationDir> createLocationDir(void);
  std::unique_ptr<HttpDir>     createHttpDir(void);
  std::unique_ptr<EventsDir>   createEventsDir(void);  

private:

};

#endif
