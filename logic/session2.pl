
%% =================================================================
%%
%% File: session02.pl
%% Author: Pedro Pérez
%% Description: Implements recursive predicates to calculate the
%%              factorial of a non-negative integer and count the
%%              digits of a non-negative integer.
%%
%% This file demonstrates the use of recursion in Prolog through
%% two examples:
%%
%% 1. Factorial: Computes the factorial of a non-negative integer
%%    using a recursive definition.
%%
%% 2. Digit counting: Determines the number of digits in a
%%    non-negative integer by repeatedly dividing it by 10.
%%
%% Both predicates use a base case to stop recursion and a
%% recursive case to progressively reduce the input.
%%
%% =================================================================

%% -----------------------------------------------------------------
%% Factorial
%% -----------------------------------------------------------------

%% factorial(+N, -Result)
%% Computes the factorial of a non-negative integer N.
%%
%% The base case states that the factorial of zero is one.
%% The recursive case reduces N by one, computes the factorial
%% of the smaller value, and multiplies the result by N.
%%
%% Mathematical definition:
%%   0! = 1
%%   N! = N * (N - 1)!, for N > 0.

factorial(0, 1).
factorial(N, Result) :-
    N > 0,
    N1 is N - 1,
    factorial(N1, R1),
    Result is R1 * N.

%% -----------------------------------------------------------------
%% Digit counting
%% -----------------------------------------------------------------

%% count_digits(+N, -Result)
%% Counts the number of decimal digits in a non-negative integer N.
%%
%% The base case states that a number smaller than 10 has one digit.
%% The recursive case divides N by 10, counts the digits of the
%% resulting value, and adds one to the count.
%%
%% This implementation uses arithmetic division to progressively
%% reduce the input until the base case is reached.

count_digits(N, 1) :- N < 10.
count_digits(N, Result) :-
    N >= 10,
    N1 is N // 10,
    count_digits(N1, R1),
    Result is R1 + 1.