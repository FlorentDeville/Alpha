# Styleguide

Here are all the rules I follow. But sometimes I change my mind and I don't change the entire codebase so it's possible old code is not following those rules.

## Indentation

Tabs are 4 characters so identation is also 4 characters. Used the tab character preferably.
I'm not a savage, I don't write python code or any other language using identation for scope so as long as the code is visually consistant and easy to read, I'm happy.

## Braces

The opening brace comes in a new line. Don't put the opening brace at the end of a line or you'll end up in hell writing php for the rest of eternity.
```
void Bar(void)
{
	Foo();
}
```

## Names

### Classes, Methods, Namespaces

I use PascalCase, sometimes called UpperCamelCase. The first letter is an upper case. The first letter of every word is upper case. There is nothing between words.
```
namespace GlobalName
{
	class FooBar
	{
		void MySuperFunction();
	}
}
```

### Variables

I use camelCase for variable.

I add prefixes for members of classes:
- m_ for members
- s_ for static

Global variable uses g_.
Pointers name start with the letter p.
```
char* g_pGlobalPointer;

namespace Foo
{
	class Bar
	{
		char* m_pTexturePointer;
		static int s_instanceCounter;
	};
}
```

## Constants

Constant are upper case, everywhere.

## Enum

Enum names are using PascalCase and enum values are upper case (because they are constants).
```
enum Direction
{
	LEFT,
	RIGHT,
	UP,
	DOWN
};
```

## Macro

The name of the macro must be in upper case.
If you need to use macro, think again you are probably wrong. If you really need macro, read the previous sentence. Macros are already widely used for the reflection system and I hope one day I can get rid of it.

## Template

Just like macro, don't use template. I use template in certain systems like the reflection because I couldn't think of any other way.

## Inheritance

Inheritance is fine. But multiple inheritance is bad. If for some reason I think multiple inheritance is a good idea, remember when working on Snowdrop and spent weeks debugging stupid crashes because entities were using static_cast instead of dynamic_cast.