/****************************************************************************
**
** Copyright (c) 2020 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/

#include <stdlib.h>
#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <cmocka.h>
#include <unistd.h>
#include <stdio.h>

#include <amxc/amxc.h>
#include <amxp/amxp.h>

#include <amxd/amxd_common.h>

#include "test_amxd_path.h"

#define UNUSED __attribute__((unused))

void test_can_split_path(UNUSED void **state) {
    amxc_var_t path_parts;
    amxc_string_t path;

    int index = 0;
    const char *verify[] = {
        "Device.", "Interface.", "1.", "Stats."
    };

    amxc_string_init(&path, 0);
    amxc_var_init(&path_parts);

    assert_int_equal(amxd_path_split("Device.Interface.1.Stats.", &path_parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&path_parts), AMXC_VAR_ID_LIST);
    assert_false(amxc_llist_is_empty(&path_parts.data.vl));
    assert_int_equal(amxc_llist_size(&path_parts.data.vl), 4);

    amxc_var_for_each(var, (&path_parts)) {
        const char *txt = amxc_var_constcast(cstring_t, var);
        printf("%s\n", txt);
        assert_string_equal(txt, verify[index]);
        index++;
    }

    amxc_string_join_var(&path, &path_parts, "");
    assert_string_equal(amxc_string_get(&path, 0), "Device.Interface.1.Stats.");

    amxc_string_clean(&path);
    amxc_var_clean(&path_parts);
}

void test_can_split_search_path_wildcard(UNUSED void **state) {
    amxc_var_t path_parts;
    amxc_string_t path;

    int index = 0;
    const char *verify[] = {
        "Device.Interface.", "*", ".Stats."
    };
    amxc_string_init(&path, 0);
    amxc_var_init(&path_parts);

    assert_int_equal(amxd_path_split("Device.Interface.*.Stats.", &path_parts, amxd_build_search_path_parts), 0);
    assert_int_equal(amxc_var_type_of(&path_parts), AMXC_VAR_ID_LIST);
    assert_false(amxc_llist_is_empty(&path_parts.data.vl));
    assert_int_equal(amxc_llist_size(&path_parts.data.vl), 3);

    amxc_var_for_each(var, (&path_parts)) {
        const char *txt = amxc_var_constcast(cstring_t, var);
        printf("%s\n", txt);
        assert_string_equal(txt, verify[index]);
        index++;
    }

    amxc_string_join_var(&path, &path_parts, "");
    assert_string_equal(amxc_string_get(&path, 0), "Device.Interface.*.Stats.");

    amxc_string_clean(&path);
    amxc_var_clean(&path_parts);
}

void test_can_split_search_path_expression(UNUSED void **state) {
    amxc_var_t path_parts;
    amxc_string_t path;
    char *fixed = NULL;
    int index = 0;
    const char *verify[] = {
        "Device.Interface.", "[Enable==true]", ".Stats.PacketsReceived"
    };
    amxc_string_init(&path, 0);
    amxc_var_init(&path_parts);

    assert_int_equal(amxd_path_split("Device.Interface.[Enable==true].Stats.PacketsReceived", &path_parts, amxd_build_search_path_parts), 0);
    assert_int_equal(amxc_var_type_of(&path_parts), AMXC_VAR_ID_LIST);
    assert_false(amxc_llist_is_empty(&path_parts.data.vl));
    assert_int_equal(amxc_llist_size(&path_parts.data.vl), 3);

    amxc_var_for_each(var, (&path_parts)) {
        const char *txt = amxc_var_constcast(cstring_t, var);
        printf("%s\n", txt);
        assert_string_equal(txt, verify[index]);
        index++;
    }
    amxc_string_join_var(&path, &path_parts, "");
    assert_string_equal(amxc_string_get(&path, 0), "Device.Interface.[Enable==true].Stats.PacketsReceived");

    fixed = amxd_path_get_fixed(&path_parts, false);
    assert_string_equal(fixed, "Device.Interface.");

    free(fixed);
    amxc_string_clean(&path);
    amxc_var_clean(&path_parts);
}

void test_is_search_path(UNUSED void **state) {
    amxc_var_t path_parts;
    char *fixed = NULL;
    amxc_var_init(&path_parts);

    assert_int_equal(amxd_path_split("Device.Interface.[Enable==true].Stats.PacketsReceived", &path_parts, NULL), 0);
    assert_true(amxd_is_search_path(&path_parts));
    fixed = amxd_path_get_fixed(&path_parts, false);
    assert_string_equal(fixed, "Device.Interface.");
    free(fixed);

    assert_int_equal(amxd_path_split("Device.Interface.1.Stats.PacketsReceived", &path_parts, NULL), 0);
    assert_false(amxd_is_search_path(&path_parts));
    fixed = amxd_path_get_fixed(&path_parts, false);
    assert_string_equal(fixed, "Device.Interface.1.Stats.");
    free(fixed);

    assert_false(amxd_is_search_path(NULL));

    amxc_var_clean(&path_parts);
    assert_false(amxd_is_search_path(&path_parts));
}

void test_can_split_empty_path(UNUSED void **state) {
    amxc_var_t path_parts;

    amxc_var_init(&path_parts);

    assert_int_equal(amxd_path_split("", &path_parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&path_parts), AMXC_VAR_ID_LIST);
    assert_true(amxc_llist_is_empty(&path_parts.data.vl));

    assert_int_equal(amxd_path_split("", &path_parts, amxd_build_search_path_parts), 0);
    assert_int_equal(amxc_var_type_of(&path_parts), AMXC_VAR_ID_LIST);
    assert_true(amxc_llist_is_empty(&path_parts.data.vl));

    amxc_var_clean(&path_parts);
}

void test_can_split_null_path(UNUSED void **state) {
    amxc_var_t path_parts;

    amxc_var_init(&path_parts);

    assert_int_equal(amxd_path_split(NULL, &path_parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&path_parts), AMXC_VAR_ID_LIST);
    assert_true(amxc_llist_is_empty(&path_parts.data.vl));

    assert_int_equal(amxd_path_split(NULL, &path_parts, amxd_build_search_path_parts), 0);
    assert_int_equal(amxc_var_type_of(&path_parts), AMXC_VAR_ID_LIST);
    assert_true(amxc_llist_is_empty(&path_parts.data.vl));

    amxc_var_clean(&path_parts);
}

void test_split_fails_with_null_variant(UNUSED void **state) {
    assert_int_not_equal(amxd_path_split("Device.Interface.1.Stats", NULL, NULL), 0);
    assert_int_not_equal(amxd_path_split("Device.Interface.1.Stats", NULL, amxd_build_search_path_parts), 0);
}

