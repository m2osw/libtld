/* TLD library -- TLD validation command line tools
 * Copyright (c) 2011-2025  Made to Order Software Corp.  All Rights Reserved
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

/** \file
 * \brief Command line tool to convert a UTF-8 domain to punycode and vice versa.
 *
 * This tool is used to convert a domain name from UTF-8 to punycode (the
 * names starting with xn-- and using base 36 codes).
 *
 * It can also be used to do the reverse and convert an ASCII only domain
 * name that include xn-- punycode back to full UTF-8 domain names.
 *
 * The idn2 library is used for the job. It verifies that the characters
 * are considered valid. Segment length are correct, etc.
 */

// libtld
//
#include    <libtld/tld.h>


// C++
//
#include    <iostream>
#include    <memory>
#include    <string>
#include    <vector>


// idn2
//
#include    <idn2.h>



std::string to_lower(std::string const & s)
{
    std::string l;
    l.reserve(s.length());
    for(auto const & c : s)
    {
        l += c >= 'A' && c <= 'Z' ? c | 0x020 : c;
    }
    return l;
}


bool decode_domain(std::string const & d)
{
    char * raw_utf8(nullptr);
    std::string lower_domain(to_lower(d));
    int const r(idn2_to_unicode_8z8z(lower_domain.c_str(), &raw_utf8, 0));
    std::unique_ptr<char, decltype(&idn2_free)> ascii_guard(raw_utf8, &idn2_free);
    if(r != IDN2_OK || raw_utf8 == nullptr)
    {
        std::cerr
            << "error: conversion failed for \""
            << d
            << "\": "
            << idn2_strerror(r)
            << ".\n";
        return false;
    }
    tld_result result(tld_validate_domain(d));
    if(result != TLD_RESULT_SUCCESS)
    {
        std::cerr
            << "error: validation failed for: \""
            << d
            << "\".\n";
        return false;
    }

    std::cout << raw_utf8 << "\n";

    return true;
}


bool encode_domain(std::string const & d)
{
    char * raw_ascii(nullptr);
    std::string lower_domain(to_lower(d));
    int const r(idn2_to_ascii_8z(lower_domain.c_str(), &raw_ascii, IDN2_NONTRANSITIONAL | IDN2_NFC_INPUT));
    std::unique_ptr<char, decltype(&idn2_free)> ascii_guard(raw_ascii, &idn2_free);
    if(r != IDN2_OK || raw_ascii == nullptr)
    {
        std::cerr
            << "error: conversion failed for \""
            << d
            << "\": "
            << idn2_strerror(r)
            << ".\n";
        return false;
    }
    tld_result result(tld_validate_domain(raw_ascii));
    if(result != TLD_RESULT_SUCCESS)
    {
        std::cerr
            << "error: validation failed for: \""
            << d
            << "\".\n";
        return false;
    }

    std::cout << raw_ascii << "\n";

    return true;
}


void usage()
{
    std::cout << "Usage: convert-utf8-domain [-h|--help] [-d|--decode] [-e|--encode] [-] [domain ...]\n"
                 "Where:\n"
                 " -h | --help       prints out this help screen and exits.\n"
                 " -d | --decode     use the decoder; input should be punycode domain names.\n"
                 " -e | --encode     use the encoder; input should be UTF-8 domain names.\n"
                 " -V | --version    output the version and exit.\n"
                 " -                 read domain names from stdin.\n"
                 " domain ...        one or more domain names to convert.\n";
}


int main(int argc, char *argv[])
{
    std::vector<std::string> domains;
    bool decode(false);
    bool help(false);
    bool use_stdin(false);
    for(int idx(1); idx < argc; ++idx)
    {
        if(argv[idx][0] == '-')
        {
            if(argv[idx][1] == '-')
            {
                // long options
                //
                if(strcmp(argv[idx], "--help") == 0)
                {
                    help = true;
                }
                else if(strcmp(argv[idx], "--decode") == 0)
                {
                    decode = true;
                }
                else if(strcmp(argv[idx], "--encode") == 0)
                {
                    decode = false;
                }
                else if(strcmp(argv[idx], "--version") == 0)
                {
                    std::cout << LIBTLD_VERSION << std::endl;
                    return 1;
                }
                else
                {
                    std::cerr
                        << "error: unknown command line option "
                        << argv[idx]
                        << ".\n";
                    help = true;
                }
            }
            else if(argv[idx][1] == '\0')
            {
                use_stdin = true;
            }
            else
            {
                // short options
                //
                int const l(strlen(argv[idx]));
                for(int j(1); j < l; ++j)
                {
                    switch(argv[idx][j])
                    {
                    case 'd':
                        decode = true;
                        break;

                    case 'e':
                        decode = false;
                        break;

                    case 'h':
                        help = true;
                        break;

                    case 'V':
                        std::cout << LIBTLD_VERSION << std::endl;
                        return 1;

                    default:
                        std::cerr
                            << "error: unknown command line option -"
                            << argv[idx][j]
                            << ".\n";
                        help = true;
                        break;

                    }
                }
            }
        }
        else
        {
            domains.push_back(argv[idx]);
        }
    }

    if(help)
    {
        usage();
        return 1;
    }

    if(!domains.empty()
    && use_stdin)
    {
        std::cerr
            << "error: you cannot specify domain names on the command line and use '-' (read from stdin) together.\n";
        return 1;
    }

    if(domains.empty()
    && !use_stdin)
    {
        std::cerr
            << "error: you need to specify at least one domain name or '-'.\n";
        return 1;
    }

    bool result(true);
    if(use_stdin)
    {
        std::string d;
        while(std::getline(std::cin, d))
        {
            result = (decode ? decode_domain(d) : encode_domain(d)) && result;
        }
    }
    else
    {
        for(auto const & d : domains)
        {
            result = (decode ? decode_domain(d) : encode_domain(d)) && result;
        }
    }

    return result ? 0 : 1;
}

// vim: ts=4 et sw=4
