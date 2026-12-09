
%% =================================================================
%%
%% File: session01.pl
%% Author: Pedro Pérez
%% Description: Knowledge base representing the genealogy of the
%%              Greek gods.
%%
%% This file defines facts and rules to represent the genealogy
%% of the Greek gods. It includes predicates to identify the
%% gender of each god, establish parent-child relationships,
%% and infer family relationships such as sons, daughters,
%% siblings, and ancestors.
%%
%% It also defines the truth tables for the logical operations
%% AND, OR, and NOT using Prolog facts.
%%
%% The genealogical information is based on the following diagram:
%% arbol-genealogico-dioses-griegos.png
%%
%% =================================================================

%% -----------------------------------------------------------------
%% Gender
%% -----------------------------------------------------------------

%% male(?X)
%% Succeeds if X is a male Greek god.
male(caos).
male(erbo).
male(urano).
male(eter).
male(crios).
male(cronos).
male(ceo).
male(oceano).
male(japeto).
male(hiperion).
male(poseidon).
male(hades).
male(zeus).
male(helios).
male(eros).

%% female(?X)
%% Succeeds if X is a female Greek goddess.
female(nix).
female(gea).
female(hemera).
female(temis).
female(rea).
female(febe).
female(tetis).
female(tia).
female(mnemosine).
female(leto).
female(hestia).
female(hera).
female(demeter).
female(pleyone).
female(metis).
female(climene).
female(selene).
female(eos).
female(afrodita).

%% -----------------------------------------------------------------
%% Parent-child relationships
%% -----------------------------------------------------------------

%% father(?X, ?Y)
%% Succeeds if X is the father of Y.
father(caos, erbo).
father(caos, urano).
father(caos, eter).
father(caos, nix).
father(caos, gea).
father(caos, hemera).
father(urano, temis).
father(urano, crios).
father(urano, cronos).
father(urano, rea).
father(urano, febe).
father(urano, ceo).
father(urano, oceano).
father(urano, tetis).
father(urano, japeto).
father(urano, tia).
father(urano, hiperion).
father(urano, mnemosine).
father(urano, afrodita).
father(ceo, leto).
father(cronos, hestia).
father(cronos, hades).
father(cronos, poseidon).
father(cronos, hera).
father(cronos, zeus).
father(cronos, demeter).
father(oceano, pleyone).
father(oceano, metis).
father(oceano, climene).
father(hiperion, helio).
father(hiperion, selene).
father(hiperion, eos).

%% mother(?X, ?Y)
%% Succeeds if X is the mother of Y.
mother(gea, temis).
mother(gea, crios).
mother(gea, cronos).
mother(gea, rea).
mother(gea, febe).
mother(gea, ceo).
mother(gea, oceano).
mother(gea, tetis).
mother(gea, japeto).
mother(gea, tia).
mother(gea, hiperion).
mother(gea, mnemosine).
mother(febe, leto).
mother(rea, hestia).
mother(rea, hades).
mother(rea, poseidon).
mother(rea, hera).
mother(rea, zeus).
mother(rea, demeter).
mother(tetis, pleyone).
mother(tetis, metis).
mother(tetis, climene).
mother(tia, helio).
mother(tia, selene).
mother(tia, eos).
mother(afrodita, eros).

%% parent(?X, ?Y)
%% Succeeds if X is a parent of Y, regardless of gender.
parent(X, Y) :- father(X, Y).
parent(X, Y) :- mother(X, Y).

%% -----------------------------------------------------------------
%% Family relationships
%% -----------------------------------------------------------------

%% son(?X, ?Y)
%% Succeeds if X is a son of Y.
%% X must be male and Y must be a parent of X.
son(X, Y) :- male(X), parent(Y, X).

%% daughter(?X, ?Y)
%% Succeeds if X is a daughter of Y.
%% X must be female and Y must be a parent of X.
daughter(X, Y) :- female(X), parent(Y, X).

%% sibling(?X, ?Y)
%% Succeeds if X and Y share both their father and their mother.
%% The predicate excludes the case in which X and Y are the same individual.
sibling(X, Y) :-
    father(A, X), father(A, Y),
    mother(B, X), mother(B, Y),
    X \== Y.

%% -----------------------------------------------------------------
%% Ancestry
%% -----------------------------------------------------------------

%% ancestor(?X, ?Y)
%% Succeeds if X is an ancestor of Y.
%%
%% The first rule defines the base case: X is an ancestor of Y
%% when X is a direct parent of Y.
%%
%% The second rule defines the recursive case: X is an ancestor
%% of Y when X is a parent of Z and Z is an ancestor of Y.
ancestor(X, Y) :- parent(X, Y).
ancestor(X, Y) :- parent(X, Z), ancestor(Z, Y).

%% -----------------------------------------------------------------
%% Logical operations
%% -----------------------------------------------------------------

%% and(?X, ?Y, ?Result)
%% Defines the truth table for the logical AND operation.
%% X and Y are binary inputs (0 or 1), and Result is their conjunction.
and(0, 0, 0).
and(0, 1, 0).
and(1, 0, 0).
and(1, 1, 1).

%% or(?X, ?Y, ?Result)
%% Defines the truth table for the logical OR operation.
%% X and Y are binary inputs (0 or 1), and Result is their disjunction.
or(0, 0, 0).
or(0, 1, 1).
or(1, 0, 1).
or(1, 1, 1).

%% not(?X, ?Result)
%% Defines the truth table for the logical NOT operation.
%% X is a binary input (0 or 1), and Result is its negation.
not(0, 1).
not(1, 0).