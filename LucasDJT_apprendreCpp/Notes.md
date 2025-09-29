# NOTES

## CMD

```sh
g++ -o ./bin/Main main.cpp
./bin/Main
```

## Quelques codes

```cpp
#include <iostream> // Bibliothèque iostream
#include <string> // Bibliothèque pour inclure la gestion des strings

using namespace std; // Récupère dans une certaine Bibliothèque

int main(){ // main
    int age(16); // Initialiser une variable age qui contient la valeur 16
    int& ageRef(age); // Réalise une référence nommée ageRef qui est accrochée à la valeur age
    bool verifier(true); // Le boolean en C++
    char lettre('a');
    string prenom("Lucas"), nom("DJT"); // Déclaration de plusieurs Strings
    string inconnu; // déclaration sans valeur
    cout << "Hello, World!" << endl; // cout = print // endl = \n // << = , 
    cout << "Votre age est : " << age << endl; // Println avec une variable
    return 0; // comme le c
}
```

## Quelques notes

### Variables
Les variables sont tous les mêmes que Java sauf "bool" pour représenter le boolean.
TYPE NOM(VALEUR);
TYPE NOM = VALEUR; (tjrs possible)

Lorsqu'on fait une référence sur une variable, elle doit être du même type que cette dernière