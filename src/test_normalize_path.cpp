#include <string>
#include <string_view>
#include <vector>
#include <iostream>

bool NormalizePath(std::string_view in, std::string& out)
{
	out.clear();

	if (in.empty())
	{
		out = "/";
		return true;
	}
	
	// preserve the trailing slash if the raw path end with '/'
	const bool keepTrailing = (in.size() > 1 && in.back() == '/');

	std::vector<std::string_view> segments;
	segments.reserve(8);

	std::size_t segStart = 0;
	// TODO: will we enfore leading slash -> absolute paths
	// if yes, if (in[0] != '/) return false;
	while (segStart < in.size() && segStart < in.size())
	{
		while (segStart < in.size() && in[segStart] == '/')
            ++segStart;

        if (segStart >= in.size())
            break;

        std::size_t segEnd = segStart;
        while (segEnd < in.size() && in[segEnd] != '/')
            ++segEnd;
		// const std::size_t len = segEnd - segStart;
		std::string_view segment = in.substr(segStart, segEnd - segStart);
		
		if (segment == ".")
			;//ignore /a/./b/ -> /a/b/
		else if (segment == "..")
		{
			if (segments.empty())
				return false; //for server reject it (403/400)
			segments.pop_back(); // /a/b/../c -> /a/b/c
		}
		else
			segments.push_back(segment);
		segStart = segEnd;
	}
	out.push_back('/');
	for (std::size_t k = 0; k < segments.size(); ++k)
	{
		out.append(segments[k].data(), segments[k].size());
		if (k + 1 < segments.size())
			out.push_back('/');
	}
	if (keepTrailing && out.size() > 1)
		out.push_back('/');
	return (true);
}

// --- Test helper ---
void Test(const std::string& input)
{
    std::string normalized;
    bool ok = NormalizePath(input, normalized);

    std::cout << "Input:      \"" << input << "\"\n";
    if (ok)
        std::cout << "Normalized: \"" << normalized << "\"\n";
    else
        std::cout << "Normalized: <REJECTED>\n";
    std::cout << "--------------------------------\n";
}

int main()
{
    Test("/");
    Test("");
    Test("////");
    Test("/a/b/c");
    Test("/a//b///c");
    Test("/a/./b/");
    Test("/a/b/../c");
    Test("/a/b/../");
    Test("/a/../");
    Test("/../a");
    Test("/a/../../b");
    Test("/a/./././");
    Test("/a/b/c/../../..");
    Test("/a/b/c/../../../");
    Test("/a/b/c/../../../../");

    return 0;
}
