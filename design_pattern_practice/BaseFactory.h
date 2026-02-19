#pragma once
#include<string>
#include<iostream>
class BaseFactory
{
private:
	BaseFactory();
	virtual ~BaseFactory()=0;
	std::string name;
	int money;
	int age;
public:
	virtual void suitable();
	virtual void produce();
};

