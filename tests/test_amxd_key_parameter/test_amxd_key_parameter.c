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
#include <signal.h>
#include <sys/signalfd.h>
#include <string.h>

#include <amxc/amxc.h>
#include <amxp/amxp_signal.h>
#include <amxp/amxp_slot.h>
#include <amxp/amxp_expression.h>

#include <amxd/amxd_common.h>
#include <amxd/amxd_transaction.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_object_expression.h>

#include "test_amxd_key_parameter.h"

#define UNUSED __attribute__((unused))

static amxd_dm_t dm;

static void test_build_dm(void) {
    amxd_object_t *object = NULL;
    amxd_object_t *child_object = NULL;
    amxd_param_t *param = NULL;

    assert_int_equal(amxd_dm_init(&dm), 0);

    assert_int_equal(amxd_object_new(&object, amxd_object_singleton, "MyObject"), 0);
    assert_int_equal(amxd_dm_add_root_object(&dm, object), 0);

    assert_int_equal(amxd_object_new(&child_object, amxd_object_template, "ChildObject"), 0);
    assert_int_equal(amxd_object_add_object(object, child_object), 0);

    assert_int_equal(amxd_param_new(&param, "Param1", AMXC_VAR_ID_CSTRING), 0);
    assert_int_equal(amxd_param_set_attr(param, amxd_pattr_key, true), 0);
    assert_int_equal(amxd_object_add_param(child_object, param), 0);
    assert_int_equal(amxd_param_new(&param, "Param2", AMXC_VAR_ID_BOOL), 0);
    assert_int_equal(amxd_object_add_param(child_object, param), 0);
    assert_int_equal(amxd_param_new(&param, "Param3", AMXC_VAR_ID_UINT32), 0);
    assert_int_equal(amxd_object_add_param(child_object, param), 0);

    assert_int_equal(amxd_object_new(&child_object, amxd_object_singleton, "TestSingleton"), 0);
    assert_int_equal(amxd_param_new(&param, "Param1", AMXC_VAR_ID_CSTRING), 0);
    assert_int_equal(amxd_object_add_param(child_object, param), 0);
    assert_int_equal(amxd_object_add_object(object, child_object), 0);

    assert_int_equal(amxd_object_new(&child_object, amxd_object_mib, "TestMib"), 0);
    assert_int_equal(amxd_param_new(&param, "Param1", AMXC_VAR_ID_CSTRING), 0);
    assert_int_equal(amxd_object_add_param(child_object, param), 0);
    assert_int_equal(amxd_dm_store_mib(&dm, child_object), 0);
}

int test_key_parameter_setup(UNUSED void **state) {
    test_build_dm();
    return 0;
}

int test_key_parameter_teardown(UNUSED void **state) {
    amxd_dm_clean(&dm);

    return 0;
}

void test_key_flag_is_set(UNUSED void **state) {
    amxd_object_t *object = amxd_dm_findf(&dm, "MyObject.ChildObject");
    amxd_param_t *param = amxd_object_get_param_def(object, "Param1");

    assert_true(amxd_param_is_attr_set(param, amxd_pattr_key));
}

void test_can_add_key_param_if_no_instances_exist(UNUSED void **state) {
    amxd_object_t *object = NULL;
    amxd_param_t *param = NULL;

    object = amxd_dm_findf(&dm, "MyObject.ChildObject");
    assert_int_equal(amxd_param_new(&param, "ParamExtra", AMXC_VAR_ID_CSTRING), 0);
    assert_int_equal(amxd_param_set_attr(param, amxd_pattr_key, true), 0);
    assert_int_equal(amxd_object_add_param(object, param), 0);
}

void test_key_parameters_must_be_set(UNUSED void **state) {
    amxd_trans_t transaction;
    amxd_object_t *object = NULL;

    amxd_trans_init(&transaction);
    amxd_trans_select_pathf(&transaction, "MyObject.ChildObject");
    amxd_trans_add_inst(&transaction, 1, NULL);
    assert_int_not_equal(amxd_trans_apply(&transaction, &dm), 0);
    object = amxd_dm_findf(&dm, "MyObject.ChildObject.1");
    assert_ptr_equal(object, NULL);

    amxd_trans_clean(&transaction);
    amxd_trans_select_pathf(&transaction, "MyObject.ChildObject");
    amxd_trans_add_inst(&transaction, 1, NULL);
    amxd_trans_set_value(cstring_t, &transaction, "Param1", "TheKeyValue");
    assert_int_not_equal(amxd_trans_apply(&transaction, &dm), 0);
    object = amxd_dm_findf(&dm, "MyObject.ChildObject.1");
    assert_ptr_equal(object, NULL);

    amxd_trans_clean(&transaction);
    amxd_trans_select_pathf(&transaction, "MyObject.ChildObject");
    amxd_trans_add_inst(&transaction, 1, NULL);
    amxd_trans_set_value(cstring_t, &transaction, "Param1", "TheKeyValue");
    amxd_trans_set_value(cstring_t, &transaction, "ParamExtra", "TheKeyValue");
    assert_int_equal(amxd_trans_apply(&transaction, &dm), 0);
    object = amxd_dm_findf(&dm, "MyObject.ChildObject.1");
    assert_ptr_not_equal(object, NULL);

    amxd_trans_clean(&transaction);
}

void test_key_parameters_must_be_unique(UNUSED void **state) {
    amxd_trans_t transaction;
    amxd_object_t *object = NULL;

    amxd_trans_init(&transaction);
    amxd_trans_select_pathf(&transaction, "MyObject.ChildObject");
    amxd_trans_add_inst(&transaction, 2, NULL);
    amxd_trans_set_value(cstring_t, &transaction, "Param1", "TheKeyValue");
    amxd_trans_set_value(cstring_t, &transaction, "ParamExtra", "TheKeyValue");
    assert_int_not_equal(amxd_trans_apply(&transaction, &dm), 0);
    object = amxd_dm_findf(&dm, "MyObject.ChildObject.2");
    assert_ptr_equal(object, NULL);

    amxd_trans_clean(&transaction);
    amxd_trans_select_pathf(&transaction, "MyObject.ChildObject");
    amxd_trans_add_inst(&transaction, 2, NULL);
    amxd_trans_set_value(cstring_t, &transaction, "Param1", "OtherValue");
    amxd_trans_set_value(cstring_t, &transaction, "ParamExtra", "TheKeyValue");
    assert_int_equal(amxd_trans_apply(&transaction, &dm), 0);
    object = amxd_dm_findf(&dm, "MyObject.ChildObject.2");
    assert_ptr_not_equal(object, NULL);

    amxd_trans_clean(&transaction);
}

void test_can_not_add_key_params_if_instances_exist(UNUSED void **state) {
    amxd_object_t *object = NULL;
    amxd_param_t *param = NULL;

    object = amxd_dm_findf(&dm, "MyObject.ChildObject");
    assert_int_equal(amxd_param_new(&param, "ParamExtra2", AMXC_VAR_ID_CSTRING), 0);
    assert_int_equal(amxd_param_set_attr(param, amxd_pattr_key, true), 0);
    assert_int_not_equal(amxd_object_add_param(object, param), 0);

    assert_ptr_equal(amxd_param_get_owner(param), NULL);
    assert_ptr_equal(amxd_object_get_param_def(object, "ParamExtra2"), NULL);

    amxd_param_delete(&param);
}

void test_can_not_unset_key_attr(UNUSED void **state) {
    amxd_object_t *object = NULL;
    amxd_param_t *param = NULL;

    object = amxd_dm_findf(&dm, "MyObject.ChildObject");
    param = amxd_object_get_param_def(object, "ParamExtra");
    assert_int_not_equal(amxd_param_set_attr(param, amxd_pattr_key, false), 0);

    object = amxd_dm_findf(&dm, "MyObject.ChildObject.1");
    param = amxd_object_get_param_def(object, "ParamExtra");
    assert_int_not_equal(amxd_param_set_attr(param, amxd_pattr_key, false), 0);
}

void test_can_not_delete_key_parameter(UNUSED void **state) {
    amxd_object_t *object = NULL;
    amxd_param_t *param = NULL;

    object = amxd_dm_findf(&dm, "MyObject.ChildObject");
    param = amxd_object_get_param_def(object, "ParamExtra");
    assert_int_not_equal(amxd_param_delete(&param), 0);
    param = amxd_object_get_param_def(object, "ParamExtra");
    assert_ptr_not_equal(param, NULL);

    object = amxd_dm_findf(&dm, "MyObject.ChildObject.1");
    param = amxd_object_get_param_def(object, "ParamExtra");
    assert_int_not_equal(amxd_param_delete(&param), 0);
    param = amxd_object_get_param_def(object, "ParamExtra");
    assert_ptr_not_equal(param, NULL);
}

void test_can_not_add_key_param_to(UNUSED void **state) {
    amxd_object_t *object = NULL;
    amxd_param_t *param = NULL;

    assert_int_equal(amxd_param_new(&param, "TestParam", AMXC_VAR_ID_CSTRING), 0);
    assert_int_equal(amxd_param_set_attr(param, amxd_pattr_key, true), 0);

    // singleton
    object = amxd_dm_findf(&dm, "MyObject.TestSingleton");
    assert_ptr_not_equal(object, NULL);
    assert_int_not_equal(amxd_object_add_param(object, param), 0);
    assert_ptr_equal(amxd_object_get_param_def(object, "TestParam"), NULL);
    assert_ptr_equal(amxd_param_get_owner(param), NULL);

    // mib
    object = amxd_dm_get_mib(&dm, "TestMib");
    assert_ptr_not_equal(object, NULL);
    assert_int_not_equal(amxd_object_add_param(object, param), 0);
    assert_ptr_equal(amxd_object_get_param_def(object, "TestParam"), NULL);
    assert_ptr_equal(amxd_param_get_owner(param), NULL);

    // instance
    object = amxd_dm_findf(&dm, "MyObject.ChildObject.1");
    assert_ptr_not_equal(object, NULL);
    assert_int_not_equal(amxd_object_add_param(object, param), 0);
    assert_ptr_equal(amxd_object_get_param_def(object, "TestParam"), NULL);
    assert_ptr_equal(amxd_param_get_owner(param), NULL);

    amxd_param_delete(&param);
}

void test_can_not_set_key_attr_on_params_of(UNUSED void **state) {
    amxd_object_t *object = NULL;
    amxd_param_t *param = NULL;

    // singleton
    object = amxd_dm_findf(&dm, "MyObject.TestSingleton");
    assert_ptr_not_equal(object, NULL);
    param = amxd_object_get_param_def(object, "Param1");
    assert_ptr_not_equal(param, NULL);
    assert_int_not_equal(amxd_param_set_attr(param, amxd_pattr_key, true), 0);

    // mib
    object = amxd_dm_get_mib(&dm, "TestMib");
    assert_ptr_not_equal(object, NULL);
    param = amxd_object_get_param_def(object, "Param1");
    assert_ptr_not_equal(param, NULL);
    assert_int_not_equal(amxd_param_set_attr(param, amxd_pattr_key, true), 0);

    // instance
    object = amxd_dm_findf(&dm, "MyObject.ChildObject.1");
    assert_ptr_not_equal(object, NULL);
    param = amxd_object_get_param_def(object, "Param2");
    assert_ptr_not_equal(param, NULL);
    assert_int_not_equal(amxd_param_set_attr(param, amxd_pattr_key, true), 0);

    // template with instances
    object = amxd_dm_findf(&dm, "MyObject.ChildObject");
    assert_ptr_not_equal(object, NULL);
    param = amxd_object_get_param_def(object, "Param2");
    assert_ptr_not_equal(param, NULL);
    assert_int_not_equal(amxd_param_set_attr(param, amxd_pattr_key, true), 0);
}

void test_object_has_key_parameters(UNUSED void **state) {
    amxd_object_t *object = NULL;

    object = amxd_dm_findf(&dm, "MyObject.TestSingleton");
    assert_ptr_not_equal(object, NULL);
    assert_false(amxd_object_has_keys(object));

    object = amxd_dm_get_mib(&dm, "TestMib");
    assert_ptr_not_equal(object, NULL);
    assert_false(amxd_object_has_keys(object));

    object = amxd_dm_findf(&dm, "MyObject.ChildObject.1");
    assert_ptr_not_equal(object, NULL);
    assert_true(amxd_object_has_keys(object));

    object = amxd_dm_findf(&dm, "MyObject.ChildObject");
    assert_ptr_not_equal(object, NULL);
    assert_true(amxd_object_has_keys(object));
}

void test_can_build_key_expression(UNUSED void **state) {
    amxc_var_t key_params;
    amxp_expr_t *expr = NULL;
    amxd_object_t *object = NULL;

    amxc_var_init(&key_params);
    object = amxd_dm_findf(&dm, "MyObject.ChildObject");

    amxc_var_set_type(&key_params, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &key_params, "Param1", "test");
    amxc_var_add_key(cstring_t, &key_params, "ParamExtra", "test");
    assert_int_equal(amxd_object_new_key_expr(object, &expr, &key_params), 0);
    assert_ptr_not_equal(expr, NULL);
    assert_false(amxd_object_has_matching_instances(object, expr));

    amxp_expr_delete(&expr);
    amxc_var_clean(&key_params);

    amxc_var_set_type(&key_params, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &key_params, "Param1", "TheKeyValue");
    amxc_var_add_key(cstring_t, &key_params, "ParamExtra", "TheKeyValue");
    assert_int_equal(amxd_object_new_key_expr(object, &expr, &key_params), 0);
    assert_ptr_not_equal(expr, NULL);
    assert_true(amxd_object_has_matching_instances(object, expr));

    amxp_expr_delete(&expr);
    amxc_var_clean(&key_params);
}

void test_amxd_object_add_instance_verifies_keys(UNUSED void **state) {
    amxd_object_t *object = NULL;
    amxd_object_t *instance = NULL;
    amxc_var_t key_params;
    amxc_var_t *param1 = NULL;
    amxc_var_t *paramextra = NULL;

    amxc_var_init(&key_params);
    amxc_var_set_type(&key_params, AMXC_VAR_ID_HTABLE);
    param1 = amxc_var_add_key(cstring_t, &key_params, "Param1", "TheKeyValue");
    paramextra = amxc_var_add_key(cstring_t, &key_params, "ParamExtra", "TheKeyValue");

    object = amxd_dm_findf(&dm, "MyObject.ChildObject");
    assert_int_not_equal(amxd_object_add_instance(object, &instance, NULL, 0, &key_params), 0);
    assert_ptr_equal(instance, NULL);

    amxc_var_set(cstring_t, param1, "Unique");
    assert_int_equal(amxd_object_add_instance(object, &instance, NULL, 0, &key_params), 0);
    assert_ptr_not_equal(instance, NULL);

    amxc_var_set(cstring_t, paramextra, "Unique");
    assert_int_equal(amxd_object_add_instance(object, NULL, NULL, 0, &key_params), 0);

    amxc_var_clean(&key_params);
}

void test_can_check_object_has_key_parameters(UNUSED void **state) {
    amxd_object_t *object = NULL;

    object = amxd_dm_findf(&dm, "MyObject.ChildObject");
    assert_true(amxd_object_has_keys(object));

    object = amxd_dm_findf(&dm, "MyObject.TestSingleton");
    assert_false(amxd_object_has_keys(object));

    object = amxd_dm_findf(&dm, "MyObject.ChildObject.1");
    assert_true(amxd_object_has_keys(object));

    assert_false(amxd_object_has_keys(NULL));
}