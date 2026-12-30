/*
 * treecc arena ownership types for C++17.
 *
 * Copyright (C) 2026  Southern Storm Software, Pty Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * As a special exception, when this file is copied by treecc into
 * a treecc output file, you may use that output file without restriction.
 */

template <class T>
class YYPTR
{
  public:
	YYPTR() = default;
	YYPTR(std::nullptr_t) noexcept
	{
	}
	YYPTR(const YYPTR &) = default;
	YYPTR(YYPTR &&other) noexcept
		: yy__node(std::exchange(other.yy__node, nullptr))
	{
	}

	template <class U,
			  class = std::enable_if_t<std::is_convertible_v<U *, T *>>>
	YYPTR(const YYPTR<U> &other) noexcept
		: yy__node(other.yy__node)
	{
	}

	template <class U,
			  class = std::enable_if_t<std::is_convertible_v<U *, T *>>>
	YYPTR(YYPTR<U> &&other) noexcept
		: yy__node(std::exchange(other.yy__node, nullptr))
	{
	}

	YYPTR &operator=(const YYPTR &) = default;
	YYPTR &operator=(YYPTR &&other) noexcept
	{
		yy__node = std::exchange(other.yy__node, nullptr);
		return *this;
	}

	T *get() const noexcept
	{
		return yy__node;
	}
	T &operator*() const noexcept
	{
		return *yy__node;
	}
	T *operator->() const noexcept
	{
		return yy__node;
	}
	explicit operator bool() const noexcept
	{
		return yy__node != nullptr;
	}
	void reset() noexcept
	{
		yy__node = nullptr;
	}

  private:
	friend class YYNODESTATE;
	template <class U>
	friend class YYPTR;

	explicit YYPTR(T *node) noexcept
		: yy__node(node)
	{
	}

	T *yy__node = nullptr;
};

template <class T, class U>
bool operator==(const YYPTR<T> &left, const YYPTR<U> &right) noexcept
{
	return left.get() == right.get();
}

template <class T, class U>
bool operator!=(const YYPTR<T> &left, const YYPTR<U> &right) noexcept
{
	return left.get() != right.get();
}

template <class T>
bool operator==(const YYPTR<T> &left, std::nullptr_t) noexcept
{
	return !left;
}

template <class T>
bool operator==(std::nullptr_t, const YYPTR<T> &right) noexcept
{
	return !right;
}

template <class T>
bool operator!=(const YYPTR<T> &left, std::nullptr_t) noexcept
{
	return static_cast<bool>(left);
}

template <class T>
bool operator!=(std::nullptr_t, const YYPTR<T> &right) noexcept
{
	return static_cast<bool>(right);
}

struct yy__destroy_node
{
	template <class T>
	void operator()(T *node) const noexcept
	{
		node->~T();
	}
};
