/* TLD library -- test the TLD interface
 * Copyright (c) 2011-2026  Made to Order Software Corp.  All Rights Reserved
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
 * \brief Test the tld() function like an end user.
 *
 * This file implements various tests verifying the tld() function.
 * The tests defined here are not for coverage but rather edge
 * cases which could be hard to expect in a full coverage test.
 */

/* libtld */
#include    <libtld/tld.h>
#include    <libtld/tld_data.h>
#include    <libtld/tld_file.h>


/* C */
#include    <assert.h>
#include    <limits.h>
#include    <stdio.h>
#include    <stdlib.h>
#include    <string.h>






int err_count = 0;
int verbose = 0;

/*
 * This test calls the tld() function with all the TLDs and then
 * with wrong TLDs to make sure that the tld() functions works as
 * expected.
 *
 * extern enum tld_result tld(const char *uri, struct tld_info *info);
 */


char *              g_filename1 = "../../BUILD/Debug/contrib/libtld/libtld/tlds.tld";
char *              g_filename2 = "../libtld/tlds.tld";
struct tld_file *   g_tld_file = NULL;


/* we get access to the table with all the TLDs so we can go through them all
 * the library does not give direct access by default... (although maybe we
 * could give users access to the data)
 */
void load_tlds()
{
    enum tld_file_error err;

    err = tld_file_load(g_filename1, &g_tld_file);
    if(err == TLD_FILE_ERROR_NONE)
    {
        return;
    }

    err = tld_file_load(g_filename2, &g_tld_file);
    if(err == TLD_FILE_ERROR_NONE)
    {
        return;
    }

    fprintf(stderr, "fatal error: could not read TLD files \"%s\" or \"%s\".\n",
                        g_filename1, g_filename2);
    exit(1);
}


void free_tlds()
{
    tld_file_free(&g_tld_file);
}


/** \brief Build an extension from any offset.
 *
 * Create a domain name extensions from any entry in the TLD
 * descriptions.
 *
 * \param[in] offset  The offset in the tld_descriptions table
 * \param[in,out] uri  The URI buffer
 *
 * \return true if the first TLD is a star ("*").
 */
int cat_ext(int offset, char * uri)
{
    int                             o, has_star;
    uint32_t                        k, l;
    struct tld_description const *  tld;
    char const *                    name;
    char *                          d = uri;

    while(*d != '\0')
    {
        ++d;
    }

    tld = tld_file_description(g_tld_file, offset);
    name = tld_file_string(g_tld_file, tld->f_tld, &l);

    // verify that the names do match between the library TLDs file and
    // our copy of the file
    {
        struct tld_file const * lib_tld = tld_get_tlds();
        tld = tld_file_description(lib_tld, offset);
        uint32_t length = 2000;
        char const * name2 = tld_file_string(lib_tld, tld->f_tld, &length);
        if(l != length || memcmp(name, name2, l) != 0)
        {
            fprintf(stderr, "error: the names in our and the library files do not match: [%.*s] vs [%.*s]\n",
                            l, name, length, name2);
            abort();
        }
    }

    has_star = l == 1 && name[0] == '*';

    if(!has_star)
    {
        *d++ = '.';
        for(; l > 0 && *name != '\0'; --l)
        {
            *d++ = *name++;
        }
        //strcat(uri, ".");
        //strncat(uri, name, l);
    }
    o = offset;
    for(k = offset + 1; k < g_tld_file->f_descriptions_count; ++k)
    {
        tld = tld_file_description(g_tld_file, k);
        if(o >= tld->f_start_offset
        && o < tld->f_end_offset)
        {
            /* found a parent */
            name = tld_file_string(g_tld_file, tld->f_tld, &l);
            if(l != 1 || name[0] != '*')
            {
                *d++ = '.';
                for(; *name != '\0' && l > 0; --l)
                {
                    *d++ = *name++;
                }
            }
            else
            {
                fprintf(stderr, "fatal error: found \"*\" at the wrong place; it's only supported as the very first segment.\n");
                exit(1);
            }
            o = k;
            k = tld->f_end_offset;
        }
    }

    *d = '\0';

    return has_star;
}




struct test_domain
{
    char const *        f_domain;
    enum tld_result     f_result;
    int                 f_offset;
};


const struct test_domain g_domains[] =
{
    {
        "advisor-z2-ngprod-1997768525.us-west-2.elb.amazonaws.com",
        TLD_RESULT_SUCCESS,
        28,
    },
    {
        "us-west-2.elb.amazonaws.com",
        TLD_RESULT_SUCCESS,
        0,
    },
    {
        "m2osw.com",
        TLD_RESULT_SUCCESS,
        5,
    },
    {
        ".com",
        TLD_RESULT_SUCCESS,
        0,
    },
    {
        "com",
        TLD_RESULT_NO_TLD,
        -1,
    },
    {
        ".ar",
        TLD_RESULT_SUCCESS,
        0,
    },
    {
        "int.ar",
        TLD_RESULT_SUCCESS,
        0,
    },
    {
        "blah.int.ar",
        TLD_RESULT_SUCCESS,
        4,
    },
    {
        "orange.blah.int.ar",
        TLD_RESULT_SUCCESS,
        11,
    },
    {
        "congresodelalengua3.ar",   /* congresodelalengua3 is an exceptional 2nd level */
        TLD_RESULT_SUCCESS,
        19,
    },
    {
        "special.congresodelalengua3.ar",   /* congresodelalengua3 is an exceptional 2nd level */
        TLD_RESULT_SUCCESS,
        27,
    },
    {
        "night-club.kawasaki.jp",
        TLD_RESULT_SUCCESS,
        0,
    },
    {
        "orange.night-club.kawasaki.jp",
        TLD_RESULT_SUCCESS,
        6,
    },
    {
        "a-really-long-name-is-not-considered-valid-when-more-than-63-chars.com",
        TLD_RESULT_BAD_URI,
        -1,
    },
    {
        "very.many.sub-domain.names.can.make.the.uri.more.than.the.allowed.253.characterss.because.the.dns.limit.is.255.bytes.total.but.that.includes.an.extra.size.and.the.null.terminator.so.we.cannot.have.that.many.names.after.all.although.frankly.this.is.huge.com",
        TLD_RESULT_BAD_URI,
        -1,
    },
    {
        "ending.dot.com.",
        TLD_RESULT_NOT_FOUND,
        -1,
    },
};


/*
 * This tests various ad hoc domains with expected results.
 *
 * This way we can verify specific things we want to check.
 */
void test_specific()
{
    for(size_t idx = 0; idx < sizeof(g_domains) / sizeof(g_domains[0]); ++idx)
    {
        struct tld_info info;
        enum tld_result r = tld(g_domains[idx].f_domain, &info);
        if(verbose)
        {
            fprintf(
                  stderr
                , "info: domain \"%s\" returned %d and TLD is \"%s\"\n"
                , g_domains[idx].f_domain
                , r
                , g_domains[idx].f_domain + info.f_offset);
        }

        if(r != g_domains[idx].f_result)
        {
            fprintf(stderr, "error: testing domain \"%s\" got result %d, expected %d and TLD of \"%s\"\n",
                        g_domains[idx].f_domain, r, g_domains[idx].f_result,
                        g_domains[idx].f_domain + g_domains[idx].f_offset);
            ++err_count;
        }
        else if(info.f_offset != g_domains[idx].f_offset)
        {
            fprintf(stderr, "error: testing domain \"%s\" got offset %d, expected %d and TLD of \"%s\"\n",
                        g_domains[idx].f_domain, info.f_offset, g_domains[idx].f_offset,
                        g_domains[idx].f_domain + info.f_offset);
            ++err_count;
        }
    }
}


/*
 * This test goes through all the domain names and extracts the domain,
 * sub-domains and TLDs. (Or at least verifies that we get the correct
 * information in order to do so.)
 *
 * It builds a URI with zero to many sub-domain names, adds a specific
 * domain name, then append a complete TLD. The result is then checked
 * with the tld() function from the library. The tld() is expected to
 * either return VALID or INVALID but nothing else (since all those
 * TLDs exist in our table.) Then we verify that the returned offset is
 * a perfect match.
 */
void test_all()
{
    char const * sub_domains[] = {
        "",
        "www.",
        "tld.",
        "george.snap.",
        "very.long.sub.domain.ext.en.sion.here."
        "host.%20.space."
        "host.%fa.u-acute."
        "host.%FA.U-acute."
    };
    struct tld_info                 info;
    char                            uri[256], extension_uri[256];
    char const *                    name;
    uint32_t                        i, j, l, p, offset, max_subdomains;
    int                             has_star, sub_has_star;
    enum tld_result                 r;
    struct tld_description const  * tld_desc;
    struct tld_description const  * sub_tld;

    max_subdomains = sizeof(sub_domains) / sizeof(sub_domains[0]);

    for(i = 0; i < g_tld_file->f_descriptions_count; ++i)
    {
        for(j = 0; j < max_subdomains; ++j)
        {
            strcpy(uri, sub_domains[j]);
            strcat(uri, "domain-name");
            has_star = cat_ext(i, uri);

            /* just in case make sure that we did not overflow the buffer */
            if(strlen(uri) >= sizeof(uri))
            {
                fprintf(stderr, "fatal error: the URI \"%s\" is longer than the uri[] array.\n", uri);
                exit(1);
            }

            /* reset the structure so we can verify it gets initialized */
            memset(&info, 0xFE, sizeof(info));

            r = tld(uri, &info);
#if 0
            if(i == 5108)
            {
                for(size_t l = 0; l < sizeof(info); ++l)
                {
                    if((l % 16) == 0 && l > 0)
                    {
                        fprintf(stderr, "\n");
                    }
                    fprintf(stderr, "0x%02X ", ((unsigned char*)&info)[l]);
                }
                fprintf(stderr, "\nresult for [%s]: category[%d], status[%d/%%d n.a.], country[%s],"
                                    " tld[%s], offset[%d]\n",
                        uri,
                        (int)info.f_category,
                        (int)info.f_status, //(int)tld_descriptions[i].f_status,
                        info.f_country,
                            info.f_tld, (int)info.f_offset);
            }
#endif
            p = i;
            tld_desc = tld_file_description(g_tld_file, i);
            if(tld_desc->f_status == TLD_STATUS_EXCEPTION)
            {
                if(tld_desc->f_exception_apply_to == USHRT_MAX)
                {
                    fprintf(stderr, "error: domain name for \"%s\" (%d) is said to be an exception but it has no apply-to parameter. (result: %d)\n",
                            uri, i, r);
                    ++err_count;
                }
                else
                {
                    p = tld_desc->f_exception_apply_to;
                }
            }
            if(tld_desc->f_status == TLD_STATUS_VALID)
            {
                if(r != TLD_RESULT_SUCCESS)
                {
                    fprintf(stderr, "error: valid domain name for \"%s\" (%d) could not be extracted successfully (returned: %d)\n",
                            uri, i, r);
                    ++err_count;
                }
                else if(has_star)
                {
                    /* the "domain-name" is absorbed as part of the TLD */
                    int expected = strlen(sub_domains[j]);
                    if(expected != 0)
                    {
                        --expected;     /* ignore the "." */
                    }
                    if(info.f_offset != expected)
                    {
                        fprintf(stderr, "error: valid domain name for \"%s\" (%d) could not be extracted successfully (offset: %d, expected: %d)\n",
                                uri, i,
                                info.f_offset, expected);
                        ++err_count;
                    }
                }
                else
                {
                    /* verify the top domain name */
                    if(info.f_offset < 11)
                    {
                        fprintf(stderr, "error: somehow the top domain name in \"%s\" (%d) cannot properly be extracted\n",
                                uri, i);
                        ++err_count;
                    }
                    else if(strncmp(uri + info.f_offset - 11, "domain-name", 11) != 0)
                    {
                        fprintf(stderr, "error: valid domain name for \"%s\" (%d) could not be extracted successfully (offset: %d)\n",
                                uri, i, info.f_offset);
                        ++err_count;
                    }
                    /*
                    else
                        fprintf(stderr, "valid: \"%s\" -> \"%s\"\n", uri, info.f_tld);
                    */
                }
            }
            else if(tld_desc->f_status == TLD_STATUS_EXCEPTION)
            {
                if(r != TLD_RESULT_SUCCESS)
                {
                    fprintf(stderr, "error: exceptional domain name for \"%s\" (%d) could not be extracted successfully (returned: %d)\n",
                            uri, i, r);
                    ++err_count;
                }
                else
                {
                    extension_uri[0] = '\0';
                    cat_ext(p, extension_uri);
                    if(strcmp(info.f_tld, extension_uri) != 0)
                    //if(strncmp(uri + info.f_offset - 11, "domain-name", 11) != 0)
                    {
                        fprintf(stderr, "error: exceptional domain name for \"%s\" (%d/%d) could not be extracted successfully as \"%s\" (offset: %d)\n",
                                uri, i, p, extension_uri, info.f_offset);
                        ++err_count;
                    }
                    /*
                    else
                        fprintf(stderr, "valid: \"%s\" -> \"%s\"\n", uri, info.f_tld);
                    */
                }
            }
            else
            {
                sub_has_star = 0;
                if(tld_desc->f_status == TLD_STATUS_UNUSED
                && tld_desc->f_start_offset != USHRT_MAX)
                {
                    sub_tld = tld_file_description(g_tld_file, tld_desc->f_start_offset);
                    name = tld_file_string(g_tld_file, sub_tld->f_tld, &l);
                    sub_has_star = l == 1 && name[0] == '*';
                }
                if(sub_has_star)
                {
                    if(tld_desc->f_status == TLD_STATUS_UNUSED)
                    {
                        /* this is a special case, an entry such as:
                         *
                         *     *.blah.com
                         *
                         * and when the status in the TLDS file is UNUSED,
                         * it means the result is going to be SUCCESS
                         * and VALID...
                         */
                        if(info.f_status == TLD_STATUS_VALID)
                        {
                            if(r != TLD_RESULT_SUCCESS)
                            {
                                fprintf(stderr, "error: domain name for \"%s\" (%d) could not be extracted as expected (returned: %d) [1]\n",
                                        uri, i, r);
                                ++err_count;
                            }
                        }
                        else if(info.f_status == TLD_STATUS_DEPRECATED)
                        {
                            if(r != TLD_RESULT_INVALID)
                            {
                                fprintf(stderr, "error: domain name for \"%s\" (%d) could not be extracted as expected (returned: %d) [2]\n",
                                        uri, i, r);
                                ++err_count;
                            }
                        }
                    }
                    else if(tld_desc->f_status == TLD_STATUS_DEPRECATED)
                    {
                        /* this is a special case, an entry such as
                         *
                         *     *.blah,com
                         *
                         * was deprecated so we expected all the statuses
                         * and results to be DEPRECATED.
                         */
                        if(r != TLD_RESULT_INVALID
                        || info.f_status != TLD_STATUS_DEPRECATED)
                        {
                            fprintf(stderr, "error: domain name for \"%s\" (%d) could not be extracted as expected (returned: %d, info status: %d) [3]\n",
                                    uri, i, r, info.f_status);
                            ++err_count;
                        }
                    }
                    else
                    {
                        fprintf(stderr, "error: unexpected status for domain name \"%s\" (%d) URI (expects UNUSED or DEPRECATED; returned: %d).\n",
                                uri, i, r);
                        ++err_count;
                    }
                }
                else if(r != TLD_RESULT_INVALID)
                {
                    fprintf(stderr, "error: domain name for \"%s\" (%d) could not be extracted as expected (returned: %d) [4]\n",
                            uri, i, r);
                    ++err_count;
                }
                else if(p != i)
                {
                    extension_uri[0] = '\0';
                    cat_ext(p, extension_uri);
                    if(strcmp(info.f_tld, extension_uri) != 0)
                    {
                        fprintf(stderr, "error: other domain name for \"%s\" (%d) could not be extracted successfully (returned: %d/%s != %s) [5]\n",
                                uri, i, r, info.f_tld, extension_uri);
                        ++err_count;
                    }
                    /*
                    else
                        fprintf(stderr, "?? invalid: \"%s\" -> \"%s\"\n", uri, info.f_tld); 
                    */
                }
                else if(has_star)
                {
                    // if there is a start, the entry may be deprecated
                    // we still need to find the correct domain
                    //
                    offset = info.f_offset;
                    if(offset != 0)
                    {
                        ++offset;
                    }
                    if(strncmp(uri + offset, "domain-name", 11) != 0)
                    {
                        fprintf(stderr, "error: other domain name for \"%s\" (%d) could not be extracted successfully (returned: %d/%.11s offset %d) [6]\n",
                                uri, i, r, uri + offset, offset);
                        ++err_count;
                    }
                }
                else
                {
                    if(info.f_offset < 11)
                    {
                        fprintf(stderr, "error: while checking \"%s\" (%d) found an invalid offset (%d < 11).\n",
                                uri, i, info.f_offset);
                        ++err_count;
                    }
                    else if(strncmp(uri + info.f_offset - 11, "domain-name", 11) != 0)
                    {
                        fprintf(stderr, "error: other domain name for \"%s\" (%d) could not be extracted successfully (returned: %d/%.11s offset %d) [7]\n",
                                uri, i, r, uri + info.f_offset - 11, info.f_offset);
                        ++err_count;
                    }
                    /*
                    else
                        fprintf(stderr, "?? invalid: \"%s\" -> \"%s\"\n", uri, info.f_tld); 
                    */
                }
            }
        }
    }
}


/*
 * This test checks out URIs that end with an invalid TLD. This is
 * expected to return an error every single time.
 */
void test_unknown()
{
    struct bad_data
    {
        const char *        f_uri;
    };
    struct bad_data d[] =
    {
        { "this.is.wrong" },
        { "missing.tld" },
        { ".net.absolutely.com.no.info.on.this" }
    };
    struct tld_info info;
    int i, max;
    enum tld_result r;

    max = sizeof(d) / sizeof(d[0]);
    for(i = 0; i < max; ++i)
    {
        memset(&info, 0xFE, sizeof(info));
        r = tld(d[i].f_uri, &info);
        if(r != TLD_RESULT_NOT_FOUND)
        {
            fprintf(stderr, "error: the invalid URI \"%s\" was found by tld()!\n", d[i].f_uri);
            ++err_count;
        }
    }
}




void test_invalid()
{
    struct tld_info undefined_info;
    struct tld_info clear_info;
    struct tld_info info;
    enum tld_result r;

    /*
     * We reset the undefined_info the same way we reset the info
     * structure because the alignment on 64bits may add another
     * 4 bytes at the end of the structure that are not otherwise
     * accessible.
     */
    memset(&undefined_info, 0xFE, sizeof(undefined_info));
    undefined_info.f_category  = TLD_CATEGORY_UNDEFINED;
    undefined_info.f_status    = TLD_STATUS_UNDEFINED;
    memset(undefined_info.f_country, 0, sizeof(undefined_info.f_country));
    undefined_info.f_tld       = (const char *) 0;
    undefined_info.f_offset    = -1;
    undefined_info.f_tld_index = -1;

    memset(&clear_info, 0xFE, sizeof(clear_info));

    /* test: NULL */
    info = clear_info;
    r = tld(NULL, &info);
    if(r != TLD_RESULT_NULL)
    {
        fprintf(stderr, "error: the NULL URI did not return the TLD_RESULT_NULL result.\n");
        ++err_count;
    }
    if(memcmp(&info, &undefined_info, sizeof(info)) != 0)
    {
        fprintf(stderr, "error: the NULL URI did not return a reset info structure.\n");
        ++err_count;
    }

    /* test: "" */
    info = clear_info;
    r = tld("", &info);
    if(r != TLD_RESULT_NULL)
    {
        fprintf(stderr, "error: the \"\" URI did not return the TLD_RESULT_NULL result.\n");
        ++err_count;
    }
    if(memcmp(&info, &undefined_info, sizeof(info)) != 0)
    {
        fprintf(stderr, "error: the \"\" URI did not return a reset info structure.\n");
        ++err_count;
    }

    /* test: ".." (two periods one after another) */
    info = clear_info;
    r = tld("test..com", &info);
    if(r != TLD_RESULT_BAD_URI)
    {
        fprintf(stderr, "error: the \"test..com\" URI did not return the TLD_RESULT_BAD_URI result.\n");
        ++err_count;
    }
    if(memcmp(&info, &undefined_info, sizeof(info)) != 0)
    {
        fprintf(stderr, "error: the \"test..com\" URI did not return a reset info structure.\n");
        ++err_count;
    }

    /* test: ".." (two periods one after another) */
    info = clear_info;
    r = tld("more..test.com", &info);
    if(r != TLD_RESULT_BAD_URI)
    {
        fprintf(stderr, "error: the \"more..test.com\" URI did not return the TLD_RESULT_BAD_URI result.\n");
        ++err_count;
    }
    if(memcmp(&info, &undefined_info, sizeof(info)) != 0)
    {
        fprintf(stderr, "error: the \"more..test.com\" URI did not return a reset info structure.\n");
        ++err_count;
    }

    /* test: "noperiodanywhere" (no periods anywhere) */
    info = clear_info;
    r = tld("noperiodanywhere", &info);
    if(r != TLD_RESULT_NO_TLD)
    {
        fprintf(stderr, "error: the \"noperiodanywhere\" URI did not return the TLD_RESULT_NO_TLD result.\n");
        ++err_count;
    }
    if(memcmp(&info, &undefined_info, sizeof(info)) != 0)
    {
        fprintf(stderr, "error: the \"noperiodanywhere\" URI did not return a reset info structure.\n");
        ++err_count;
    }
}


void test_tags()
{
    struct tld_info info;
    enum tld_result result;
    const char * tld_name = "info.%e6%be%b3%e9%96%80";
    int tag_count;
    struct tld_tag_definition tag_info;

    result = tld(tld_name, &info);
    if(result != TLD_RESULT_SUCCESS)
    {
        fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI did not return a valid info structure (error: %d).\n",
                result);
        ++err_count;
        return;
    }

    if(info.f_status != TLD_STATUS_VALID)
    {
        fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI did not return a VALID status as expected.\n");
        ++err_count;
        return;
    }

    if(info.f_category != TLD_CATEGORY_COUNTRY)
    {
        fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI did not return a country category as expected, got %d instead.\n",
                        info.f_category);
        ++err_count;
        return;
    }

    if(strcmp(info.f_country, "Macao") != 0)
    {
        fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI did not return \"Macao\" as the country name.\n");
        ++err_count;
        return;
    }

    if(info.f_tld != tld_name + 4)
    {
        fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI did not return the expected f_tld pointer.\n");
        ++err_count;
        return;
    }

    if(info.f_offset != 4)
    {
        fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI did not return the expected f_offset.\n");
        ++err_count;
        return;
    }

    // info.f_tld_index -- we assume this will change, there is no real point
    //                     in testing this specifically

    tag_count = tld_tag_count(&info);
    if(tag_count < 0)
    {
        fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI returned a negative tag_count.\n");
        ++err_count;
        return;
    }
    if(tag_count != 6)
    {
        fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI was expected to have 6 tags. Edit test if new tags were added.\n");
        ++err_count;
    }

    for(int idx = 0; idx < tag_count; ++idx)
    {
        result = tld_get_tag(&info, idx, &tag_info);
        if(result != TLD_RESULT_SUCCESS)
        {
            fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI returned an error retrieving tag %d.\n", idx);
            ++err_count;
            return;
        }

        // the order in which tags are saved in not guaranteed, so we must
        // test the name and decide what to do next
        //
        if(tag_info.f_name_length == 7
        && memcmp(tag_info.f_name, "country", 7) == 0)
        {
            if(tag_info.f_value_length != 5
            || memcmp(tag_info.f_value, "Macao", 5) != 0)
            {
                fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI \"country\" name was expected to be \"Macao\".\n");
                ++err_count;
                return;
            }
        }
        else if(tag_info.f_name_length == 17
             && memcmp(tag_info.f_name, "country_full_name", 17) == 0)
        {
            if(tag_info.f_value_length != 76
            || memcmp(tag_info.f_value, "Macao Special Administrative Region of the People's Republic of China (MSAR)", 76) != 0)
            {
                fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI \"country_full_name\" was expected to be \"Macao Special Administrative Region of the People's Republic of China (MSAR)\".\n");
                ++err_count;
                return;
            }
        }
        else if(tag_info.f_name_length == 11
             && memcmp(tag_info.f_name, "description", 11) == 0)
        {
            if(tag_info.f_value_length != 12
            || memcmp(tag_info.f_value, "Macao Island", 12) != 0)
            {
                fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI \"description\" was expected to be \"Macao Island\".\n");
                ++err_count;
                return;
            }
        }
        else if(tag_info.f_name_length == 4
             && memcmp(tag_info.f_name, "note", 4) == 0)
        {
            if(tag_info.f_value_length != 5
            || memcmp(tag_info.f_value, "Macao", 5) != 0)
            {
                fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI \"note\" was expected to be \"Macao\".\n");
                ++err_count;
                return;
            }
        }
        else if(tag_info.f_name_length == 8
             && memcmp(tag_info.f_name, "language", 8) == 0)
        {
            if(tag_info.f_value_length != 20
            || memcmp(tag_info.f_value, "Chinese, Traditional", 20) != 0)
            {
                fprintf(stderr, "error: the \"info.\xE6\xBE\xB3\xE9\x96\x80\" URI \"language\" was expected to be \"Chinese, Traditional\".\n");
                ++err_count;
                return;
            }
        }
    }
}


void test_domain_validity()
{
    enum tld_result r = tld_validate_domain(NULL);
    if(r != TLD_RESULT_NULL)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a NULL pointer.\n");
        ++err_count;
    }

    r = tld_validate_domain("");
    if(r != TLD_RESULT_NULL)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for an empty string.\n");
        ++err_count;
    }

    char const * const too_long = "01234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123";
    assert(strlen(too_long) > 253);
    r = tld_validate_domain(too_long);
    if(r != TLD_RESULT_TOO_LONG)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for too long a domain name.\n");
        ++err_count;
    }

    r = tld_validate_domain("bad:character.com");
    if(r != TLD_RESULT_BAD_CHARACTER)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a domain name including a bad character.\n");
        ++err_count;
    }

    r = tld_validate_domain("bad\x01" "character.com");
    if(r != TLD_RESULT_BAD_CHARACTER)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a domain name including a bad character.\n");
        ++err_count;
    }

    r = tld_validate_domain("digits.123"); // TLD cannot just be digits
    if(r != TLD_RESULT_INVALID)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a domain name ending with a number.\n");
        ++err_count;
    }

    r = tld_validate_domain("127.0.0.1"); // an IPv4 is not a domain name
    if(r != TLD_RESULT_INVALID)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for an IPv4 address.\n");
        ++err_count;
    }

    r = tld_validate_domain("127.com"); // a number within the domain name is okay
    if(r != TLD_RESULT_SUCCESS)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a domain name which is just digits.\n");
        ++err_count;
    }

    r = tld_validate_domain("[::]"); // an IPv6 with brackets
    if(r != TLD_RESULT_BAD_CHARACTER)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a bracketed IPv6 address.\n");
        ++err_count;
    }

    r = tld_validate_domain("::1"); // an IPv6 without brackets
    if(r != TLD_RESULT_BAD_CHARACTER)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a non-bracketed IPv6 address.\n");
        ++err_count;
    }

    r = tld_validate_domain("a334:3421:10ab:3422:4bbf:f899:3ade:3221"); // a full IPv6 address
    if(r != TLD_RESULT_BAD_CHARACTER)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a full IPv6 address.\n");
        ++err_count;
    }

    r = tld_validate_domain("-start-dash.com"); // very start is a special case
    if(r != TLD_RESULT_INVALID)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a domain name starting with a dash.\n");
        ++err_count;
    }

    r = tld_validate_domain("sub-domain.-start-dash.com"); // not the very start must fail too
    if(r != TLD_RESULT_INVALID)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a domain name starting with a dash.\n");
        ++err_count;
    }

    r = tld_validate_domain("end-dash-.com");
    if(r != TLD_RESULT_INVALID)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a domain name ending with a dash.\n");
        ++err_count;
    }

    r = tld_validate_domain("end-dash.com-"); // very end is a special case
    if(r != TLD_RESULT_INVALID)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a domain TLD ending with a dash.\n");
        ++err_count;
    }

    r = tld_validate_domain("segment.too.long.0123456789012345678901234567890123456789012345678901234567890123.com");
    if(r != TLD_RESULT_TOO_LONG)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for too long a domain segment.\n");
        ++err_count;
    }

    r = tld_validate_domain("TLD.too.long.0123456789012345678901234567890123456789012345678901234567890123");
    if(r != TLD_RESULT_TOO_LONG)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for too long a domain TLD.\n");
        ++err_count;
    }

    r = tld_validate_domain("double--dash-ok.com");
    if(r != TLD_RESULT_SUCCESS)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return success for a legal double dash.\n");
        ++err_count;
    }

    r = tld_validate_domain("ab--dash-not-ok.com");
    if(r != TLD_RESULT_BAD_DOMAIN)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for an invalid double dash.\n");
        ++err_count;
    }

    r = tld_validate_domain("xn--mnchen-3ya.com");
    if(r != TLD_RESULT_SUCCESS)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a valid xn--.\n");
        ++err_count;
    }

    r = tld_validate_domain("XN--Mnchen-3YA.com");
    if(r != TLD_RESULT_SUCCESS)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a valid XN--.\n");
        ++err_count;
    }

    r = tld_validate_domain("xn--severl-MTA.xn--SEGMNTS-d9a.XN--wth-uta.Xn--pny-hoa.xN--cde-kna.XN--MARKR-ESA.com");
    if(r != TLD_RESULT_SUCCESS)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for many valid xn--.\n");
        ++err_count;
    }

    r = tld_validate_domain("xn--bad-000.com");
    if(r != TLD_RESULT_BAD_DOMAIN)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for bad punycode.\n");
        ++err_count;
    }

    r = tld_validate_domain("double--dot..com");
    if(r != TLD_RESULT_INVALID)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for an invalid double dot.\n");
        ++err_count;
    }

    r = tld_validate_domain(".starting-dot.com");
    if(r != TLD_RESULT_INVALID)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for a starting dot.\n");
        ++err_count;
    }

    r = tld_validate_domain("..double-starting-dot.com");
    if(r != TLD_RESULT_INVALID)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for an invalid (double) starting dot.\n");
        ++err_count;
    }

    r = tld_validate_domain("ending-dot.com.");
    if(r != TLD_RESULT_INVALID)
    {
        fprintf(stderr, "error: tld_validate_domain() did not return the correct value for an invalid double ending dot.\n");
        ++err_count;
    }
}




int main(int argc, char *argv[])
{
    fprintf(stderr, "testing tld version %s\n", tld_version());

    if(argc > 1)
    {
        if(strcmp(argv[1], "-v") == 0)
        {
            verbose = 1;
        }
        else
        {
            fprintf(stderr, "error: unknown command line option \"%s\"\n", argv[1]);
            exit(1);
        }
    }

    /* call all the tests, one by one
     * failures are "recorded" in the err_count global variable
     * and the process stops with an error message and exit(1)
     * if err_count is not zero.
     */
    load_tlds();
    test_specific();
    test_all();
    test_unknown();
    test_invalid();
    test_tags();
    test_domain_validity();
    free_tlds();

    if(err_count)
    {
        fprintf(stderr, "%d error%s occured.\n",
                    err_count, err_count != 1 ? "s" : "");
    }
    exit(err_count ? 1 : 0);
}

/* vim: ts=4 sw=4 et
 */
