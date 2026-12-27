	void setLocation(const std::string &filename, long linenum);
	virtual std::shared_ptr<const std::string> currFilename() const;
	virtual long currLinenum() const;

private:

	std::shared_ptr<const std::string> filename__;
	long linenum__ = 0;
