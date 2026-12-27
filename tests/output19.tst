// test the owner template that is generated for C++17

%option lang = "C++17"
%option ownership = shared
%option ptr_name = owned
%option namespace = ast

%node expression %abstract %typedef
