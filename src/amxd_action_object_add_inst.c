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

#include <amxc/amxc.h>
#include <amxp/amxp_signal.h>
#include <amxp/amxp_expression.h>

#include <amxd/amxd_types.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_action.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_object_expression.h>

#include "amxd_priv.h"
#include "amxd_object_priv.h"
#include "amxd_assert.h"

static void amxd_action_add_inst_build_retval(amxd_object_t *instance,
                                              amxc_var_t *retval) {
    uint32_t index = amxd_object_get_index(instance);
    const char *name = amxd_object_get_name(instance, AMXD_OBJECT_NAMED);
    amxc_var_set_type(retval, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(uint32_t, retval, "index", index);
    amxc_var_add_key(cstring_t, retval, "name", name);
}

static amxd_status_t amxd_action_add_inst(amxd_object_t * const template,
                                          const char *name,
                                          uint32_t index,
                                          const amxc_htable_t *params,
                                          bool set_priv,
                                          bool set_ro,
                                          amxc_var_t *retval) {
    amxd_status_t status = amxd_status_unknown_error;
    amxd_object_t *instance = NULL;
    amxp_expr_t *expr = NULL;
    uint32_t attrs = 0;

    when_true_status(amxd_object_get_type(template) != amxd_object_template,
                     exit,
                     status = amxd_status_invalid_type);
    when_true_status(amxd_object_is_attr_set(template, amxd_oattr_private) &&
                     !set_priv,
                     exit,
                     status = amxd_status_invalid_action);
    when_true_status(amxd_object_is_attr_set(template, amxd_oattr_read_only) &&
                     !set_ro,
                     exit,
                     status = amxd_status_invalid_action);

    amxc_var_clean(retval);

    status = amxd_object_build_key_expr(template, &expr, params);
    when_failed(status, exit);
    when_true_status(amxd_object_has_matching_instances(template, expr),
                     exit,
                     status = amxd_status_duplicate);

    status = amxd_object_new_instance(&instance, template, name, index);
    when_failed(status, exit);
    amxd_action_add_inst_build_retval(instance, retval);
    attrs = amxd_object_get_attrs(template);
    amxd_object_set_attrs(instance, attrs, true);

    // when adding a new instance, read-only parameters can be set
    status = amxd_action_set_values(instance, set_priv, true, params);
    when_failed(status, exit);

exit:
    amxp_expr_delete(&expr);
    return status;
}

amxd_status_t amxd_action_object_add_inst(amxd_object_t * const object,
                                          AMXD_UNUSED amxd_param_t * const p,
                                          amxd_action_t reason,
                                          const amxc_var_t * const args,
                                          amxc_var_t * const retval,
                                          AMXD_UNUSED void *priv) {
    amxd_status_t status = amxd_status_unknown_error;
    const amxc_htable_t *params = NULL;
    uint32_t index = 0;
    char *key = NULL;
    bool set_priv = false;
    bool set_ro = false;
    amxc_var_t *temp = NULL;

    when_null(object, exit);
    when_null(retval, exit);
    when_true_status(reason != action_object_add_inst,
                     exit,
                     status = amxd_status_function_not_implemented);

    temp = amxc_var_get_key(args, "index", AMXC_VAR_FLAG_DEFAULT);
    index = amxc_var_is_null(temp) ? 0 : amxc_var_dyncast(uint32_t, temp);
    temp = amxc_var_get_key(args, "name", AMXC_VAR_FLAG_DEFAULT);
    key = amxc_var_is_null(temp) ? NULL : amxc_var_dyncast(cstring_t, temp);
    temp = amxc_var_get_key(args, "parameters", AMXC_VAR_FLAG_DEFAULT);
    params = amxc_var_is_null(temp) ? NULL : amxc_var_constcast(amxc_htable_t, temp);
    temp = amxc_var_get_key(args, "set_priv", AMXC_VAR_FLAG_DEFAULT);
    set_priv = amxc_var_is_null(temp) ? false : amxc_var_dyncast(bool, temp);
    temp = amxc_var_get_key(args, "set_read_only", AMXC_VAR_FLAG_DEFAULT);
    set_ro = amxc_var_is_null(temp) ? false : amxc_var_dyncast(bool, temp);

    status = amxd_action_add_inst(object,
                                  key,
                                  index,
                                  params,
                                  set_priv,
                                  set_ro,
                                  retval);

exit:
    free(key);
    return status;
}

amxd_status_t amxd_object_add_instance(amxd_object_t *template,
                                       amxd_object_t **instance,
                                       const char *name,
                                       uint32_t index,
                                       amxc_var_t *values) {
    amxd_status_t status = amxd_status_unknown_error;
    amxc_var_t args;
    amxc_var_t *var_index = NULL;
    amxc_var_t retval;

    amxc_var_init(&args);
    amxc_var_init(&retval);
    when_null(template, exit);

    if(instance != NULL) {
        *instance = NULL;
    }

    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_set_key(&args, "parameters", values, AMXC_VAR_FLAG_COPY);
    amxc_var_add_key(bool, &args, "set_priv", true);
    amxc_var_add_key(bool, &args, "set_read_only", true);
    amxc_var_add_key(uint32_t, &args, "index", index);
    amxc_var_add_key(cstring_t, &args, "name", name);

    status = amxd_dm_invoke_action(template,
                                   NULL,
                                   action_object_add_inst,
                                   &args,
                                   &retval);
    when_failed(status, exit);

    var_index = amxc_var_get_path(&retval, "index", AMXC_VAR_FLAG_DEFAULT);
    index = amxc_var_dyncast(uint32_t, var_index);

    if(instance != NULL) {
        *instance = amxd_object_get_instance(template, NULL, index);
    }

exit:
    amxc_var_clean(&args);
    amxc_var_clean(&retval);
    return status;
}
