; Scopes
[
  (infrastructure)
  (call_expression)
  (lambda_expression)
  (subscript_expression)
  (if_statement)
  (for_statement)
  (array)
  (object)
  (interpolation)
] @local.scope

; References
(property_identifier) @local.reference

(call_expression
  (identifier) @local.reference)

(object_property
  (_)
  ":"
  (identifier) @local.reference)

(resource_expression
  (identifier) @local.reference)

(extension_statement
  name: (identifier) @local.reference)

(extension_with_statement
  name: (identifier) @local.reference)

; Definitions
(object_property
  (identifier) @local.definition
  (_))

(object_property
  (compatible_identifier) @local.definition
  (_))

(user_defined_function
  name: (identifier) @local.definition)

(module_declaration
  (identifier) @local.definition)

(import_statement
  "as"
  (identifier) @local.definition)

(import_with_statement
  "as"
  (identifier) @local.definition)

(import_functionality
  (identifier) @local.definition)

(parameter_declaration
  (identifier) @local.definition
  (_))

(parameter
  .
  (identifier) @local.definition)

(type_declaration
  (identifier) @local.definition
  (_))

(variable_declaration
  (identifier) @local.definition
  (_))

(metadata_declaration
  (identifier) @local.definition
  (_))

(output_declaration
  (identifier) @local.definition
  (_))

(extension_statement
  name: (identifier) @local.definition)

(extension_statement
  alias: (identifier) @local.definition)

(extension_with_statement
  name: (identifier) @local.definition)

(extension_with_statement
  alias: (identifier) @local.definition)

(for_statement
  "for"
  (for_loop_parameters
    (loop_variable) @local.definition
    (loop_enumerator) @local.definition))
