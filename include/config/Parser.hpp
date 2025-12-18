/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   Parser.hpp                                          :+:    :+:           */
/*                                                      +:+                   */
/*   By: jstuhrin <jstuhrin@student.codam.nl>          +#+                    */
/*                                                    +#+                     */
/*   Created: 2025/12/02 10:35:32 by jstuhrin       #+#    #+#                */
/*   Updated: 2025/12/02 10:35:34 by jstuhrin       ########   odam.nl        */
/*                                                                            */
/* ************************************************************************** */

#ifndef PARSER_HPP
#define PARSER_HPP

#include <string>
#include <vector>

#include "Lexer.hpp"

enum class Identifier
{
  Main,
  Listen,
  Server_name,
  Root,
  Index,
  Try_files,
  Alias,
  Events,
  Http,
  Server,
  Location
};

struct Node
{
    Identifier name;
    Identifier context = Identifier::Main;
    std::string lexeme;
    size_t line = 0;
    size_t col = 0;
    std::vector<Node> params;
    std::vector<Node> directives;
    std::vector<Node> nestedBlocks;
    //Token* token = nullptr;
    bool error = false;
};

class Parser
{
  public:
    Parser(Lexer& lexer);
    Parser(const Parser& other) = delete;
    Parser(Parser&& other) = delete;
    Parser& operator=(const Parser& other) = delete;
    Parser& operator=(Parser&& other) = delete;
    ~Parser() = default;

    Node* Parse();
    void PrintDetailedAST();

  private:
    // helper functions
    bool IsEof();
    bool IsBlockDirective();
    bool IsHttp();
    bool IsEvents();
    bool IsServer();
    bool IsLocation();
    bool IsLBrace();
    bool IsRBrace();
    bool IsDirective();
    bool IsSemicolon();
    bool IsParam();
    Identifier TokenKindToIdentifier(TokenKind kind);
    void Next();
    void PrintError(std::string_view errorType, std::string_view expectedMessage = "");
    void Error(std::string_view error_type, std::string_view message, bool skip, Node& node);
    void ContextError(Node& node);

    // validation
    void ValidateContext(Node& blockDirective);
    void ValidateNumberOfEventsAndHttp(Node& blockDirective);

    // parsing logic
    Node ParseDirective(Identifier context);
    void ParseLBrace(Node& blockDirective);
    void ParseRBrace(Node& blockDirective);
    void ParseBlock(Node& blockDirective);
    void ParseLocationParam(Node& blockDirective);
    Node ParseBlockDirective(Identifier context);

    // printAST
    std::string MakeSpaces(size_t level);
    std::string IdentifierToString(Identifier identifier);
    void PrintParam(std::string_view param, size_t level);
    void PrintDirective(const Node& directive, size_t level);
    void PrintBlockDirective(const Node& blockDirective, size_t level);

    Node ast_;
    Lexer& lexer_;
    Token currentToken_;
    int num_events_;
    int num_http_;
    static constexpr std::string_view kRed_ = "\033[31m";
    static constexpr std::string_view kReset_ = "\033[0m";
};

#endif
