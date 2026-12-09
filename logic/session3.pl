
%% =================================================================
%%
%% File: sesion03.pl
%% Author: Pedro Pérez
%% Description: Implements recursive predicates to perform basic
%%              operations on Prolog lists.
%%
%% This file demonstrates recursive list processing through
%% four predicates:
%%
%% 1. mmember/2: Checks whether an element belongs to a list.
%% 2. count/2: Counts the number of elements in a list.
%% 3. mappend/3: Concatenates two lists.
%% 4. mreverse/2: Reverses the elements of a list.
%%
%% Each predicate uses recursive rules and pattern matching
%% to process lists through their head and tail components.
%%
%% =================================================================

%% -----------------------------------------------------------------
%% List membership
%% -----------------------------------------------------------------

%% mmember(?X, +List)
%% Succeeds if X is an element of List.
%%
%% The first rule defines the base case: X belongs to the list
%% when it matches the head of the list.
%%
%% The recursive rule checks whether X belongs to the tail
%% of the list.

mmember(X, [X|_]).
mmember(X, [_ | Tail]) :-
    mmember(X, Tail).

%% -----------------------------------------------------------------
%% List length
%% -----------------------------------------------------------------

%% count(+List, -Result)
%% Counts the number of elements in List.
%%
%% The base case states that an empty list contains zero elements.
%%
%% The recursive case counts the elements in the tail and adds
%% one to account for the head.

count([], 0).
count([_ | Tail], Result) :-
    count(Tail, R1),
    Result is R1 + 1.

%% -----------------------------------------------------------------
%% List concatenation
%% -----------------------------------------------------------------

%% mappend(+L1, +L2, -List_Result)
%% Concatenates lists L1 and L2, producing List_Result.
%%
%% The base case states that concatenating an empty list with L2
%% produces L2.
%%
%% The recursive case preserves the head of L1 and recursively
%% concatenates its tail with L2.

mappend([], L2, L2).
mappend([Head | Tail], L2, [Head | R1]) :-
    mappend(Tail, L2, R1).

%% -----------------------------------------------------------------
%% List reversal
%% -----------------------------------------------------------------

%% mreverse(+L1, -List_Result)
%% Reverses the elements of L1, producing List_Result.
%%
%% The base case states that the reverse of an empty list
%% is an empty list.
%%
%% The recursive case reverses the tail of the input list and
%% appends the original head to the end of the resulting list.

mreverse([], []).
mreverse([Head | Tail], Result) :-
    mreverse(Tail, R1),
    mappend(R1, [Head], Result).
