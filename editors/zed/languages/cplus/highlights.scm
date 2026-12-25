;; C+ (`.cp`, `.hp`) tree-sitter highlighting.
;; Node names follow grammar.js, whose keywords and tokens come from
;; compiler/Sema/CPlusLexer.cpp and compiler/LangFeatures.h.

;; Comments and preprocessor
(comment) @comment
(preproc_directive) @keyword
(preproc_include path: (string_literal) @string)
(preproc_include path: (system_lib_string) @string)
(preproc_def name: (identifier) @constant)
(preproc_function_def name: (identifier) @function.macro)
(preproc_params (identifier) @variable.parameter)
(preproc_defined) @keyword
(preproc_arg) @string.special
(system_lib_string) @string

;; Literals
(string_literal) @string
(concatenated_string) @string
(string_content) @string
(char_literal) @character
(character) @character
(number_literal) @number
(true) @boolean
(false) @boolean
(null) @constant.builtin
(escape_sequence) @string.escape

;; Keywords
[
  "if" "else" "switch" "case" "default" "while" "do" "for"
  "return" "break" "continue" "goto"
  "struct" "union" "enum" "typedef"
  "class" "resource" "template" "typename"
  "defer" "try" "catch" "throw"
  "public" "private" "protected" "virtual"
  "sizeof" "alignof" "alignas" "offsetof" "_Generic"
] @keyword

[
  "if" "else" "switch" "case" "default" "while" "do" "for"
  "return" "break" "continue" "goto" "defer" "throw"
] @keyword.control

(storage_class_specifier) @keyword
(type_qualifier) @keyword
(ownership_modifier) @keyword
(access_specifier) @keyword
(alignas_qualifier) @keyword

;; C+ markers, annotations and attributes
(cplus_annotation) @attribute
(cplus_at_annotation) @attribute
(region_statement (cplus_marker) @keyword)
(template_declaration (cplus_marker) @punctuation.bracket)
(template_argument_list (cplus_marker) @punctuation.bracket)

;; Types
(primitive_type) @type.builtin
(sized_type_specifier) @type.builtin
(type_identifier) @type
(template_type name: (type_identifier) @type)
(struct_specifier name: (type_identifier) @type.definition)
(union_specifier name: (type_identifier) @type.definition)
(enum_specifier name: (type_identifier) @type.definition)
(class_specifier name: (type_identifier) @type.definition)
(resource_specifier name: (type_identifier) @type.definition)
(type_definition declarator: (type_identifier) @type.definition)

;; Functions and calls
(function_definition declarator: (function_declarator declarator: (identifier) @function))
(cplus_qualified_function_definition
  declarator: (function_declarator declarator: (qualified_identifier) @function))
(constructor_definition name: (type_identifier) @constructor)
(constructor_declaration name: (type_identifier) @constructor)
(declaration declarator: (function_declarator declarator: (identifier) @function))
(field_declaration declarator: (function_declarator declarator: (field_identifier) @function))
(call_expression function: (identifier) @function.call)
(call_expression function: (field_expression field: (field_identifier) @function.call))
(template_function name: (identifier) @function.call)
(call_expression function: (template_function) @function.call)
(qualified_identifier (field_identifier) @function.call)

;; Members, parameters and variables
(field_expression field: (field_identifier) @property)
(field_declaration declarator: (field_identifier) @property)
(field_identifier) @property
(parameter_declaration declarator: (identifier) @variable.parameter)
(enumerator name: (identifier) @constant)
(identifier) @variable

;; Special identifiers (keywords in the lexer, ordinary identifiers in the grammar)
((identifier) @variable.builtin
  (#eq? @variable.builtin "self"))
((identifier) @variable.builtin
  (#eq? @variable.builtin "this"))
((identifier) @function.builtin
  (#any-of? @function.builtin
    "cplus_new" "cplus_new_array" "cplus_dealloc" "cplus_move"
    "cplus_borrow" "cplus_release" "cplus_realloc" "move" "borrow"))

;; Labels
(labeled_statement label: (statement_identifier) @label)
(goto_statement label: (statement_identifier) @label)
(statement_identifier) @label

;; Operators
[
  "=" "+=" "-=" "*=" "/=" "%=" "<<=" ">>=" "&=" "^=" "|="
  "+" "-" "*" "/" "%" "==" "!=" ">" ">=" "<" "<=" "&&" "||"
  "!" "~" "&" "|" "^" "<<" ">>" "++" "--" "?" "->" "::"
] @operator

;; Punctuation
["(" ")" "[" "]" "{" "}"] @punctuation.bracket
[";" "," "." ":"] @punctuation.delimiter
