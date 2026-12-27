#ifndef PRINTABLE_H
#define PRINTABLE_H

class printable
{
  public:
	virtual ~printable() = default;

	const char *prefix() const
	{
		return "node ";
	}
};

#endif
