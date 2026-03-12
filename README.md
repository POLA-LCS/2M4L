# 2M4L | 2 Markup 4 a Language

2M4L, or SMAL (for lazy people), is an HTML transpiler written in C++17.

It provides macros and a new way to write the skeleton of your web pages.

2M4L is not a framework; it is just a transpiler, so do not expect it to make things easier for you away from HTML.

This is a for-fun project. The idea was inspired by the question: "If HTML is THAT good, why isn't there an HTML 2?"

## Example

There's nothing better than providing an example to see how this language actually looks

```clojure
[body
    (css "./style.css")
    [header
        [h1 "This is a title"]
        [nav [a "Home" "/"] [a "About" "/about"] [a "Contact" "/contact"] ]
        [button "Click Me!" onclick:"alert('Hello')"]
    ]
    [main
        /* Your main content here */
    ]
    [footer [p "All rights reserved "
        [strong "2026"] [span "to "] [a "myself" "https://github.com/POLA-LCS" "blank"]
    ]]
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
