# Copyright (c) 2011-2026  Made to Order Software Corp.  All Rights Reserved
#
# https://snapwebsites.org/project/libtld
# contact@m2osw.com
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.
#

##
## TLD compiler
##
project(tldc)
add_executable(${PROJECT_NAME}
    tldc.cpp
)
target_link_libraries(${PROJECT_NAME}
    tld
)
install(
    TARGETS
        ${PROJECT_NAME}

    RUNTIME DESTINATION
        bin

    COMPONENT
        runtime
)

##
## TLD verification command line tool
##
project(validate-tld)
add_executable(${PROJECT_NAME}
    validate_tld.cpp
)
target_link_libraries(${PROJECT_NAME}
    tld
)
install(
    TARGETS
        ${PROJECT_NAME}

    RUNTIME DESTINATION
        bin

    COMPONENT
        runtime
)

##
## Tool used to extract TLDs by index
##
project(extract-tld)
add_executable(${PROJECT_NAME}
    extract_tld.cpp
)
target_link_libraries(${PROJECT_NAME}
    tld
)
install(
    TARGETS
        ${PROJECT_NAME}

    RUNTIME DESTINATION
        bin

    COMPONENT
        runtime
)

##
## Tool used to convert UTF-8 domain names to and from punycode
##
project(convert-utf8-domain)
add_executable(${PROJECT_NAME}
    convert_utf8_domain.cpp
)
target_link_libraries(${PROJECT_NAME}
    PUBLIC
        tld
        PkgConfig::IDN2
)
install(
    TARGETS
        ${PROJECT_NAME}

    RUNTIME DESTINATION
        bin

    COMPONENT
        runtime
)

# vim: ts=4 sw=4 et
