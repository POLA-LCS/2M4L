# 2M4L | 2 Markup 4 a Language

**2M4L**, or **SMAL** (for lazy people), is a powerful HTML transpiler written in C++17. It enhances HTML development by introducing a clean, concise syntax with support for reusable **components (macros)**, attribute shorthands, and an intelligent document structure.

This is a for-fun project inspired by the question: "If HTML is THAT good, why isn't there an HTML 2?"

## Features

- **Component-Based Architecture**: Define reusable, parameterizable components for a DRY (Don't Repeat Yourself) workflow.
- **Concise Syntax**: Use `[]` for standard tags and `()` for self-closing tags.
- **Attribute Shorthands**: Quickly set IDs with `#` and classes with `.`.
- **Dynamic Interpolation**: Mix strings and variables effortlessly with concatenation support (e.g., `id: "btn-" {id}`).
- **Intelligent Document Structure**: Tags like `<title>` or `<script>` are automatically placed in the `<head>` without needing an explicit `<head>` tag.
- **Modern C++**: Built with C++17 for performance and reliability.

## Example

Here's a quick look at what you can do with SMAL:

```smal
def NavLink$(href) => [a href:{href} ."text-gray-300 hover:text-white px-3 py-2 rounded-md transition-colors"
    {$}
]

def FooterText$() => [p ."w-full text-center text-gray-500" {$}]

[title "SMAL Landing Page"]
[script src:"https://cdn.tailwindcss.com"]

[body ."bg-neutral-900 text-white h-screen font-sans grid grid-rows-[auto,1fr,auto]"

    [header ."bg-neutral-800"
        [nav ."mx-auto flex items-center justify-between p-4"
            [h1 "SMAL" ."text-2xl font-bold"]
            [div ."flex space-x-4"
                [NavLink "#home" "Home"]
                [NavLink "#about" "About"]
                [NavLink "#contact" "Contact"]
            ]
        ]
    ]

    [main ."flex flex-col p-4 text-center  justify-center items-center"
        [h1 ."text-5xl font-bold mb-4" "Build Websites Faster"]
        [p ."text-xl text-gray-400" "SMAL simplifies HTML with a clean, component-based syntax."]
    ]

    [footer ."bg-neutral-800 mt-12 py-6"
        [FooterText "Copyright © 2026 SMAL. All Rights Reserved."]
        [FooterText "THIS IS A " [strong ."text-gray-400" "FAKE"] " COPYRIGHT"]
    ]
]
```

## Syntax

The 2M4L syntax uses brackets `[]` for standard elements and parentheses `()` for "sterile" (self-closing) elements.

```bnf
<document>   ::= <tag>*

<tag>        ::= <normal_tag> | <sterile_tag>

<normal_tag>  ::= "[" <identifier> <general_content>* "]"
<sterile_tag> ::= "(" <identifier> <sterile_content>* ")"

<sterile_content> ::= <property>
                    | <class_decl>
                    | <id_decl>
                    | <string_literal>

<general_content> ::= <sterile_content>
                    | <tag>

<property>   ::= <identifier> [ ":" <string_literal> ]
<class_decl> ::= "." ( <id_or_str> | "(" <id_or_str>* ")" )
<id_decl>    ::= "#" <id_or_str>

<id_or_str>  ::= <identifier> | <string_literal>

<identifier> ::= [a-zA-Z0-9_-]+
<string_literal> ::= '"' <any_char_except_quote>* '"'
```
