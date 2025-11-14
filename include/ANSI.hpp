/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   ANSI.hpp                                           :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/14 15:34:50 by jboon         #+#    #+#                 */
/*   Updated: 2025/11/14 15:59:44 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

class ANSI
{
  public:
    using cstring = const char*;
    using uchar = unsigned char;

    cstring val;

    static cstring Bold() { return "\033[1m"; };
    static cstring ERR() { return RGB(255, 0, 0); };
    static cstring INFO() { return RGB(255, 255, 255); };
    static constexpr cstring RGB(uchar r, uchar g, uchar b) {};

  private:
    ANSI(cstring s);

    static ANSI Bold;
};
