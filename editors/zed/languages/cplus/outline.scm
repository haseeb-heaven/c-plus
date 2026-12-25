(function_definition
  declarator: (function_declarator declarator: (identifier) @name)) @item
(cplus_qualified_function_definition
  declarator: (function_declarator declarator: (qualified_identifier) @name)) @item
(constructor_definition name: (type_identifier) @name) @item
(struct_specifier name: (type_identifier) @name) @item
(union_specifier name: (type_identifier) @name) @item
(enum_specifier name: (type_identifier) @name) @item
(class_specifier name: (type_identifier) @name) @item
(resource_specifier name: (type_identifier) @name) @item
(type_definition declarator: (type_identifier) @name) @item
(preproc_def name: (identifier) @name) @item
(preproc_function_def name: (identifier) @name) @item
