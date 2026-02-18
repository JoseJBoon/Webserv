/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   BodySink.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/16 15:29:36 by bewong            #+#    #+#             */
/*   Updated: 2026/02/16 15:29:36 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef BODYSINK_HPP
#define BODYSINK_HPP

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "http/HTTPRequest.hpp"

namespace fs = std::filesystem;

namespace fs = std::filesystem;

struct IBodySink
{
    virtual ~IBodySink() {}
    virtual bool Write(std::string_view chunk) = 0;
};

class MemorySink : public IBodySink
{
  public:
    explicit MemorySink(HTTPRequest& req) : req_(req) {}

    bool Write(std::string_view chunk) override
    {
      req_.AppendBody(chunk);
      return true;
    }

  private:
    HTTPRequest& req_;
};

class FileSink : public IBodySink
{
  public:
    explicit FileSink(const fs::path& path) : path_(path), ofs_(path, std::ios::binary | std::ios::trunc) {}

    bool IsOpen() const
    {
      return ofs_.is_open();
    }

    bool Write(std::string_view chunk) override
    {
      ofs_.write(chunk.data(), static_cast<std::streamsize>(chunk.size()));
      return static_cast<bool>(ofs_);
    }

    const fs::path& GetPath() const
    {
      return path_;
    }

  private:
    fs::path path_;
    std::ofstream ofs_;
};
#endif
